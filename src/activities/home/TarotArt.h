#pragma once
#include <string_view>
#include <algorithm>
#include <GfxRenderer.h>
namespace tarotArt {
inline int cardNumber(std::string_view s){
  if(s.size()!=7||s.substr(0,5)!="card-"||s[5]<'0'||s[5]>'9'||s[6]<'0'||s[6]>'9')return -1;
  const int n=(s[5]-'0')*10+s[6]-'0';return n<78?n:-1;
}
inline bool draw(GfxRenderer& r,std::string_view id,int x,int y,int w,int h){
  const int n=cardNumber(id);if(n<0||w<50||h<70)return false;
  const int cw=std::min(w,h*2/3),ch=cw*3/2; x+=(w-cw)/2;y+=(h-ch)/2;
  auto line=[&](int a,int b,int c,int d){r.drawLine(x+a*cw/100,y+b*ch/150,x+c*cw/100,y+d*ch/150,true);};
  auto rect=[&](int a,int b,int c,int d){r.drawRect(x+a*cw/100,y+b*ch/150,std::max(1,c*cw/100),std::max(1,d*ch/150));};
  auto diamond=[&](int a,int b,int s){line(a,b-s,a+s,b);line(a+s,b,a,b+s);line(a,b+s,a-s,b);line(a-s,b,a,b-s);};
  auto star=[&](int a,int b,int s){diamond(a,b,s);line(a-s,b,a+s,b);line(a,b-s,a,b+s);};
  r.drawRoundedRect(x,y,cw,ch,2,4,true);rect(5,5,90,140);
  for(int a:{12,88})for(int b:{12,138})diamond(a,b,3);
  if(n<22){
    // Original geometric iconography, not a reproduction of an existing deck.
    switch(n){
      case 0:line(22,104,48,42);line(48,42,78,104);star(70,32,10);break;
      case 1:line(21,90,79,90);line(50,35,50,108);diamond(50,42,13);break;
      case 2:rect(22,40,15,65);rect(63,40,15,65);diamond(50,55,12);break;
      case 3:for(int a:{30,50,70}){line(a,100,a,50);diamond(a,48,11);}break;
      case 4:rect(22,42,56,64);rect(33,54,34,40);break;
      case 5:line(50,28,50,109);for(int b:{43,59,75})line(26,b,74,b);break;
      case 6:diamond(33,65,19);diamond(67,65,19);line(33,84,50,108);line(67,84,50,108);break;
      case 7:rect(23,48,54,43);diamond(32,103,10);diamond(68,103,10);line(50,30,50,48);break;
      case 8:diamond(35,70,15);diamond(65,70,15);line(50,55,50,85);break;
      case 9:line(29,103,50,40);line(50,40,71,103);star(69,37,9);break;
      case 10:diamond(50,75,34);diamond(50,75,23);star(50,75,10);break;
      case 11:line(50,35,50,108);line(23,55,77,55);diamond(23,76,11);diamond(77,76,11);break;
      case 12:line(20,33,80,33);line(50,33,50,95);diamond(50,103,11);break;
      case 13:line(24,103,77,44);line(23,44,77,103);diamond(50,73,20);break;
      case 14:diamond(27,54,12);diamond(73,91,12);line(27,66,73,79);line(27,72,73,85);break;
      case 15:diamond(50,61,23);line(27,38,37,58);line(73,38,63,58);diamond(50,103,8);break;
      case 16:rect(34,57,32,51);line(26,44,70,30);line(70,30,48,57);line(48,57,76,49);break;
      case 17:star(50,48,20);for(int a:{27,50,73})star(a,93,7);break;
      case 18:diamond(50,61,27);line(50,34,38,61);line(38,61,50,88);star(75,38,5);break;
      case 19:star(50,70,31);diamond(50,70,17);break;
      case 20:line(50,34,50,91);line(23,59,50,34);line(77,59,50,34);for(int a:{30,50,70})diamond(a,103,6);break;
      case 21:diamond(50,72,35);diamond(50,72,25);star(50,72,12);break;
    }
  }else{
    const int suit=(n-22)/14,rank=(n-22)%14+1;
    auto pip=[&](int a,int b,int s){
      if(suit==0){line(a-s,b+s,a+s,b-s);line(a-s,b+s-3,a+s,b-s-3);}
      else if(suit==1){line(a-s,b-s,a+s,b-s);line(a-s,b-s,a,b+s);line(a+s,b-s,a,b+s);line(a,b+s,a,b+s+4);}
      else if(suit==2){line(a,b-s-3,a,b+s);line(a-s,b+3,a+s,b+3);line(a,b-s-3,a-3,b-s+2);line(a,b-s-3,a+3,b-s+2);}
      else {diamond(a,b,s);star(a,b,std::max(2,s/2));}
    };
    if(rank<=10){for(int i=0;i<rank;++i){int columns=rank==1?1:2;int rows=(rank+columns-1)/columns;int a=columns==1?50:32+(i%2)*36;int b=rows==1?74:31+(i/columns)*86/(rows-1);pip(a,b,7);}}
    else{diamond(50,47,12);rect(30,61,40,46);pip(50,83,11);for(int j=0;j<rank-10;++j)star(25+j*16,121,4);}
  }
  return true;
}
}
