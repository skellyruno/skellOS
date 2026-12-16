#include "../src/shell.h"
#include <iostream>
#include <string>
using namespace skell::os;
struct Sink {std::string out;unsigned clears=0;void put(char c){out+=c;}void clear(){++clears;out.clear();}};
int main(){Shell s;Sink o;ShellInfo i{14,2,true};Shell::banner(o,i);if(o.out.find("SIGNAL   D E T E C T E D")==std::string::npos&&o.out.find("S I G N A L")==std::string::npos)return 1;
 auto send=[&](const std::string& x){bool run=true;for(char c:x)run=s.feed(c,o,i)&&run;return run;};
 if(!send("help\r\nstatus\nmem\ntasks\ndevices\n  xyz  \nhepl\b\bp\b lp\n"))return 2;
 for(auto p:{"help status mem","self-test PASS","14 (test pool","2 (cooperative model","VGA text, COM1","ERR unknown"})if(o.out.find(p)==std::string::npos)return 3;
 o.out.clear();send("hepl\b\b lp\n");o.out.clear();send("helx\bp\n");if(o.out.find("help status mem")==std::string::npos)return 4;
 o.out.clear();send(std::string(80,'a')+"\nhaltx\n");if(o.out.find("ERR input too long")==std::string::npos||o.out.find("ERR unknown")==std::string::npos)return 5;
 send("clear\n");if(o.out!="skellos> ")return 6;send("signal\n");if(o.out.find("NEM VA RU")==std::string::npos)return 7;
 if(send("halt\n")||o.out.find("SYSTEM HALTED")==std::string::npos)return 8;
 std::cout<<"PASS shell boot banner, commands, CRLF, backspace, overflow, clear, halt\n";
}
