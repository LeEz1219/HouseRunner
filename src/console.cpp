#include "game.hpp"
using std::string;

void ConsoleScreen::print(string text){
 if(log.size()>=12)log.erase(log.begin());
 log.push_back(text.substr(0,100));
}
void ConsoleScreen::enter(Game& g,Page){
 line.clear();cursor=history.size();
 if(log.empty()){print("HouseRunner    /    V" HR_VERSION "    +    OpenGL");g.command("help");}
 SDL_StartTextInput();
}
void ConsoleScreen::leave(Game&){SDL_StopTextInput();}
void ConsoleScreen::type(const char* text){
 // Backquote and tilde open and close the console, so never type them.
 for(const char* c=text;*c&&line.size()<66;c++)if(*c>=32&&*c<127&&*c!='`'&&*c!='~')line+=*c;
}
// Every key belongs to the input line, so no shortcut or binding sees it.
bool ConsoleScreen::capture(Game& g,Window*,const Press& p){
 if(!p.down)return true;
 const int k=p.code;
 // A letter bound to the console must still be typed. Function keys, the
 // keys above them and mouse buttons close it.
 if(k==Key::Escape||k==Key::Backquote||(p.action==OpenConsole&&k>=Key::F1)){g.change(Play);return true;}
 if(k==Key::Backspace&&!line.empty())line.pop_back();
 if(const int d=Key::along(k)){
  cursor=std::clamp(cursor+d,0,int(history.size()));
  line=cursor<int(history.size())?history[cursor]:"";
 }
 if(k==Key::Enter&&!line.empty()){
  if(history.size()>95)history.erase(history.begin());
  history.push_back(line);cursor=history.size();print(">  "+line);
  g.command(line);line.clear();
 }
 return true;
}
void ConsoleScreen::draw(UI& ui,Game&,float x,float y){
 constexpr U white=0xfffaffff,soft=0xffc2caca,mint=0xffc2f36a;
 float X=x-520,Y=y-219;
 ui.rect(X-24,Y-14,1088,450,0xf2111010);ui.rect(X-24,Y-14,1088,3,mint);
 ui.text("DEVELOPER CONSOLE",X,Y+32,26,white,2);
 ui.text("ESC   /   RETURN TO GAME",X+1040,Y+29,14,soft,1,2);
 int k=0;
 for(const auto& s:log)ui.text(s,X,Y+70+25*k++,17,soft,0);
 ui.rect(X,Y+370,1040,45,0x482f4f5e);ui.text(">  "+line+"_",X+13,Y+399,19,mint);
}
