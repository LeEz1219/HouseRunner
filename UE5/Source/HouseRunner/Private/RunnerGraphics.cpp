#include "RunnerGraphics.h"
#include "GlobalShader.h"
#include "ShaderParameterStruct.h"
#include "PipelineStateCache.h"
#include "RenderGraphBuilder.h"
#include "RenderGraphUtils.h"
#include "CommonRenderResources.h"
#include "GlobalRenderResources.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"
#include "RHIStaticStates.h"
#include "RHICommandList.h"

BEGIN_SHADER_PARAMETER_STRUCT(FRunnerPassParameters,)
    SHADER_PARAMETER_ARRAY(FVector4f, HRData, [96])
    SHADER_PARAMETER_SRV(ByteAddressBuffer, Vertices)
    SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Tex0)
    SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Tex1)
    SHADER_PARAMETER_RDG_TEXTURE(Texture2D, Tex2)
    SHADER_PARAMETER_SAMPLER(SamplerState, Samp0)
    SHADER_PARAMETER_SAMPLER(SamplerState, Samp1)
    SHADER_PARAMETER_SAMPLER(SamplerState, Samp2)
    RENDER_TARGET_BINDING_SLOTS()
END_SHADER_PARAMETER_STRUCT()

class FRunnerVertex : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FRunnerVertex);
    SHADER_USE_PARAMETER_STRUCT(FRunnerVertex, FGlobalShader);
public:
    using FParameters = FRunnerPassParameters;
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Params)
    {
        return IsFeatureLevelSupported(Params.Platform,ERHIFeatureLevel::SM5);
    }
};
class FRunnerPixel : public FGlobalShader
{
    DECLARE_GLOBAL_SHADER(FRunnerPixel);
    SHADER_USE_PARAMETER_STRUCT(FRunnerPixel, FGlobalShader);
public:
    using FParameters = FRunnerPassParameters;
    static bool ShouldCompilePermutation(const FGlobalShaderPermutationParameters& Params)
    {
        return IsFeatureLevelSupported(Params.Platform,ERHIFeatureLevel::SM5);
    }
};
IMPLEMENT_GLOBAL_SHADER(FRunnerVertex,"/HouseRunner/HouseRunner.usf","MainVS",SF_Vertex);
IMPLEMENT_GLOBAL_SHADER(FRunnerPixel,"/HouseRunner/HouseRunner.usf","MainPS",SF_Pixel);

namespace
{
struct FResident
{
    FBufferRHIRef Buffer;
    FShaderResourceViewRHIRef SRV;
    FTextureRHIRef Texture;
    FRHISamplerState* Sampler=nullptr;
};

// The original RGBA atlases contain display-space colors and packed material
// data. Preserve the byte values, including alpha, across the full mip chain.
FTextureRHIRef UploadImage(FRHICommandListImmediate& Cmd, const Runner::Resource& Source)
{
    int32 W=Source.width, H=Source.height;
    const int32 Levels=1+FMath::FloorLog2(uint32(FMath::Max(W,H)));
    FRHITextureCreateDesc Desc=FRHITextureCreateDesc::Create2D(TEXT("HouseRunner.Atlas"),W,H,PF_R8G8B8A8)
        .SetNumMips(uint8(Levels)).SetFlags(TexCreate_ShaderResource).SetInitActionInitializer();
    auto Init=Cmd.CreateTextureInitializer(Desc);
    const uint8* Pixels=Source.bytes.data();
    TArray<uint8> Mip;
    for(int32 Level=0;Level<Levels;++Level)
    {
        const auto Part=Init.GetTexture2DSubresource(Level);
        for(int32 Y=0;Y<H;++Y)
            FMemory::Memcpy(static_cast<uint8*>(Part.Data)+Y*Part.Stride,Pixels+Y*W*4,W*4);
        if(Level+1==Levels) break;
        const int32 NW=FMath::Max(1,W/2), NH=FMath::Max(1,H/2);
        TArray<uint8> Next;
        Next.SetNumUninitialized(NW*NH*4);
        for(int32 Y=0;Y<NH;++Y)
        for(int32 X=0;X<NW;++X)
        {
            const uint8* A=Pixels+8*(Y*W+X);
            const int32 DX=W>1?4:0, DY=H>1?W*4:0;
            for(int32 C=0;C<4;++C)
                Next[4*(X+NW*Y)+C]=uint8((A[C]+A[C+DX]+A[C+DY]+A[C+DX+DY]+2)/4);
        }
        W=NW;H=NH;Mip=MoveTemp(Next);Pixels=Mip.GetData();
    }
    return Init.Finalize();
}

void Upload(FRHICommandListImmediate& Cmd,const Runner::Resource& Source,FResident& Item)
{
    using Runner::Kind;
    Item={};
    if(Source.kind==Kind::Vertex)
    {
        const uint32 Size=uint32(Source.bytes.size());
        auto Desc=FRHIBufferCreateDesc::CreateByteAddress(TEXT("HouseRunner.HUD"),Size,4);
        Desc.AddUsage(BUF_Static|BUF_ShaderResource);
        Desc.DetermineInitialState().SetInitActionInitializer();
        auto Init=Cmd.CreateBufferInitializer(Desc);
        Init.WriteData(Source.bytes.data(),Size);
        Item.Buffer=Init.Finalize();
        Item.SRV=Cmd.CreateShaderResourceView(Item.Buffer,
            FRHIViewDesc::CreateBufferSRV().SetType(FRHIViewDesc::EBufferType::Raw));
        return;
    }
    if(Source.kind==Kind::Image)
    {
        Item.Texture=UploadImage(Cmd,Source);
        Item.Sampler=Source.repeat?TStaticSamplerState<SF_Trilinear,AM_Wrap,AM_Wrap,AM_Wrap>::GetRHI()
                                  :TStaticSamplerState<SF_Trilinear>::GetRHI();
        return;
    }

}
}

class FHouseRunnerGPU
{
    TMap<uint32,FResident> Resources;
public:
    void Render(FRHICommandListImmediate& Cmd, FTextureRenderTargetResource* Dest, FTextureRenderTargetResource* Studio, const Runner::Frame& Frame)
    {
        for(const auto& Source:Frame.resources)
            Upload(Cmd,Source,Resources.FindOrAdd(Source.id));
        FRDGBuilder Graph(Cmd);
        // The game's palettes and tone mapper already emit sRGB values. Blend
        // the HUD on the same scale, then copy the bytes into an sRGB resource
        // so Canvas samples linear light and applies the display curve just once.
        FRDGTextureRef Output=RegisterExternalTexture(Graph,Dest->GetRenderTargetTexture(),TEXT("HouseRunner.Output"));
        auto DisplayDesc=FRDGTextureDesc::Create2D(Output->Desc.Extent,PF_B8G8R8A8,
            FClearValueBinding::Transparent,TexCreate_RenderTargetable|TexCreate_ShaderResource);
        FRDGTextureRef Final=Graph.CreateTexture(DisplayDesc,TEXT("HouseRunner.Composite"));
        AddClearRenderTargetPass(Graph,Final);
        auto Texture=[&](uint32 Id)->FRDGTextureRef
        {
            if(!Id) return RegisterExternalTexture(Graph,GBlackTexture->TextureRHI,TEXT("HouseRunner.Black"));
            return RegisterExternalTexture(Graph,Resources.FindChecked(Id).Texture,TEXT("HouseRunner.Surface"));
        };
        auto Sampler=[&](uint32 Id)->FRHISamplerState*
        {
            return Id?Resources.FindChecked(Id).Sampler:TStaticSamplerState<SF_Bilinear>::GetRHI();
        };
        auto View=[&](uint32 Id)->FRHIShaderResourceView*
        {
            return Id?Resources.FindChecked(Id).SRV.GetReference():nullptr;
        };
        FGlobalShaderMap* Shaders=GetGlobalShaderMap(GMaxRHIFeatureLevel);
        for(const Runner::Draw& Draw:Frame.draws)
        {
            if(!Draw.count||Draw.shader!=Runner::Shader::UI)continue;
            auto* P=Graph.AllocParameters<FRunnerPassParameters>();
            P->RenderTargets[0]=FRenderTargetBinding(Final,ERenderTargetLoadAction::ELoad);
            TShaderMapRef<FRunnerVertex> VS(Shaders);
            TShaderMapRef<FRunnerPixel> PS(Shaders);
            static_assert(sizeof(P->HRData)==sizeof(Draw.params));
            FMemory::Memcpy(&P->HRData,Draw.params.data(),sizeof(Draw.params));
            P->Vertices=View(Draw.vertices);
            P->Tex0=Texture(Draw.textures[0]);P->Samp0=Sampler(Draw.textures[0]);
            P->Tex1=Texture(Draw.textures[1]);P->Samp1=Sampler(Draw.textures[1]);
            P->Tex2=Studio&&Studio->GetRenderTargetTexture()?RegisterExternalTexture(Graph,Studio->GetRenderTargetTexture(),TEXT("HouseRunner.Portrait")):Texture(0);
            P->Samp2=TStaticSamplerState<SF_Bilinear,AM_Clamp,AM_Clamp,AM_Clamp>::GetRHI();
            ClearUnusedGraphResources(VS,PS,P);
            const FIntPoint Extent=Final->Desc.Extent;
            Graph.AddPass(RDG_EVENT_NAME("HouseRunner HUD"),P,ERDGPassFlags::Raster,
                [P,VS,PS,Extent,&Draw](FRHICommandList& List)
            {
                FGraphicsPipelineStateInitializer State;
                List.ApplyCachedRenderTargets(State);
                State.BlendState=TStaticBlendState<CW_RGBA,BO_Add,BF_SourceAlpha,BF_InverseSourceAlpha,BO_Add,BF_One,BF_InverseSourceAlpha>::GetRHI();
                State.RasterizerState=TStaticRasterizerState<FM_Solid,CM_None>::GetRHI();
                State.DepthStencilState=TStaticDepthStencilState<false,CF_Always>::GetRHI();
                State.PrimitiveType=PT_TriangleList;
                State.BoundShaderState.VertexDeclarationRHI=GEmptyVertexDeclaration.VertexDeclarationRHI;
                State.BoundShaderState.VertexShaderRHI=VS.GetVertexShader();
                State.BoundShaderState.PixelShaderRHI=PS.GetPixelShader();
                SetGraphicsPipelineState(List,State,0);
                SetShaderParameters(List,VS,VS.GetVertexShader(),*P);
                SetShaderParameters(List,PS,PS.GetPixelShader(),*P);
                List.SetViewport(float(Draw.x),float(Draw.y),0.f,
                    float(Draw.width?Draw.x+Draw.width:Extent.X),float(Draw.height?Draw.y+Draw.height:Extent.Y),1.f);
                List.DrawPrimitive(0,Draw.count/3,1);
            });
        }
        AddCopyTexturePass(Graph,Final,Output);
        Graph.Execute();
    }
};

TSharedPtr<FHouseRunnerGPU,ESPMode::ThreadSafe> NewRunnerGPU()
{
    return MakeShared<FHouseRunnerGPU,ESPMode::ThreadSafe>();
}

void DrawRunnerFrame(TSharedPtr<FHouseRunnerGPU,ESPMode::ThreadSafe> GPU,
                     FTextureRenderTargetResource* Output, FTextureRenderTargetResource* Studio, std::shared_ptr<Runner::Frame> Frame)
{
    ENQUEUE_RENDER_COMMAND(HouseRunnerRender)([GPU,Output,Studio,Frame](FRHICommandListImmediate& Cmd)
    {
        GPU->Render(Cmd,Output,Studio,*Frame);
    });
}
