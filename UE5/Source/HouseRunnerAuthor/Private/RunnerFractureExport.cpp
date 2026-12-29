#include "RunnerFractureData.h"
#include "StaticMeshCompiler.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include <stdexcept>

void ExportRunnerFractureData()
{
    using namespace RunnerFracture;
    TArray<FString> Files;
    IFileManager& Manager = IFileManager::Get();
    Manager.FindFilesRecursive(Files, *(FPaths::ProjectContentDir() / TEXT("HouseRunner/ApartmentMeshes")),
        TEXT("SM_*.uasset"), true, false, true);
    Files.Sort();
    const FString Path = FilePath(), Temp = Path + TEXT(".tmp");
    TUniquePtr<FArchive> Archive(Manager.CreateFileWriter(*Temp));
    if (!Archive) throw std::runtime_error("Cannot write fracture bank");
    TArray<FRecord> Records;
    Records.SetNum(PieceCount);
    uint32 Magic = Version;
    *Archive << Magic;
    Archive->Serialize(Records.GetData(), Records.Num() * sizeof(FRecord));
    int32 Count = 0;
    int64 Vertices = 0, Triangles = 0;
    FString Manifest = TEXT("piece,package,vertices,triangles,sections,offset,crc32\n");
    for (const FString& Filename : Files)
    {
        const FString Name = FPaths::GetBaseFilename(Filename);
        const FString Last = Name.Right(4);
        if (!Last.IsNumeric() || Name.Mid(Name.Len()-5, 1) != TEXT("_")) continue;
        const int32 Id = FCString::Atoi(*Last);
        if (!Records.IsValidIndex(Id) || Records[Id].Offset)
            throw std::runtime_error("Invalid or duplicate apartment index in fracture bank");
        FString Package;
        if (!FPackageName::TryConvertFilenameToLongPackageName(Filename, Package))
            throw std::runtime_error("Invalid fracture package path");
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name));
        if (!Mesh) throw std::runtime_error("Missing fracture source package");
        if (Mesh->IsCompiling()) FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
        FSurface Surface;
        if (!Surface.ReadLOD(Mesh))
        {
            UE_LOG(LogTemp, Error, TEXT("Invalid fracture source %s"), *Package);
            throw std::runtime_error("Invalid fracture geometry or section layout");
        }
        FRecord& Record = Records[Id];
        Record.Offset = Archive->Tell();
        Record.VertexCount = Surface.Vertices.Num();
        Record.IndexCount = Surface.Indices.Num();
        Record.SectionCount = Surface.Sections.Num();
        Record.Asset = FCrc::StrCrc32(*Mesh->GetPathName());
        Record.CRC = Surface.Checksum();
        Surface.Transfer(*Archive);
        Vertices += Record.VertexCount;
        Triangles += Record.IndexCount / 3;
        Manifest += FString::Printf(TEXT("%d,%s,%d,%d,%d,%lld,%08X\n"), Id, *Package, Record.VertexCount,
            Record.IndexCount / 3, Record.SectionCount, static_cast<int64>(Record.Offset), Record.CRC);
        if (++Count % 400 == 0)
        {
            UE_LOG(LogTemp, Display, TEXT("Fracture export %d/%d"), Count, PieceCount);
            CollectGarbage(RF_NoFlags);
        }
    }
    if (Count != PieceCount) throw std::runtime_error("Incomplete fracture geometry bank");
    const int64 Bytes = Archive->Tell();
    Archive->Seek(sizeof(Magic));
    Archive->Serialize(Records.GetData(), Records.Num() * sizeof(FRecord));
    if (!Archive->Close() || Archive->IsError()) throw std::runtime_error("Failed to flush fracture data");
    Archive.Reset();
    if (!Manager.Move(*Path, *Temp, true, false))
        throw std::runtime_error("Cannot publish fracture bank");
    if (!FFileHelper::SaveStringToFile(Manifest, *(FPaths::ProjectDir() / TEXT("Verification/Fidelity/FractureBank.csv"))))
        throw std::runtime_error("Cannot save fracture inventory");
    UE_LOG(LogTemp, Display, TEXT("Exported %d indexed fracture sources, %lld vertices, %lld triangles, %lld bytes"),
        Count, Vertices, Triangles, Bytes);
}
