#pragma once
#include "core/config.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>
namespace scit::rendering {
// v102: what his things are made of. Places are shares of his picture (assets/santa_claus_01: the sack in the corner at the top right, half of
// it, used for both sides; the boot below in the middle; fur wherever it is grey).
inline void FinishThings(std::vector<uint8_t>& rgba,unsigned w,unsigned h){
    const auto soft=[](float a,float b,float x){ const float t=std::clamp((x-a)/(b-a),0.f,1.f); return t*t*(3.f-2.f*t); };
    const auto noise=[](int x,int y){ uint32_t n=uint32_t(x)*374761393u+uint32_t(y)*668265263u; n=(n^(n>>13))*1274126177u; return float((n^(n>>16))&1023)/1023.f; };
    const auto cloud=[&](float x,float y){   // soft spots about 1 across
        const int ix=int(std::floor(x)),iy=int(std::floor(y)); const float fx=x-ix,fy=y-iy,sx=fx*fx*(3-2*fx),sy=fy*fy*(3-2*fy);
        return (noise(ix,iy)*(1-sx)+noise(ix+1,iy)*sx)*(1-sy)+(noise(ix,iy+1)*(1-sx)+noise(ix+1,iy+1)*sx)*sy;
    };
    const auto furry=[](float u,float v){ return (u>.185f && u<.265f && v<.28f) || (u<.09f && v>.40f && v<.82f) || (u<.235f && v>.60f && v<.82f) || (u>.32f && u<.42f && v>.26f && v<.35f) || (u>.875f && v>.45f && v<.65f); };
    const float k=float(w)/2048.f;
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
        const float u=(x+.5f)/w,v=(y+.5f)/h,px=x/k,py=y/k;
        uint8_t* p=&rgba[4*(size_t(y)*w+x)];
        float c[3]={float(p[0]),float(p[1]),float(p[2])};
        const float light=(c[0]+c[1]+c[2])/3.f;
        const auto mix=[&](float r,float g,float b,float a){ c[0]+=(r-c[0])*a; c[1]+=(g-c[1])*a; c[2]+=(b-c[2])*a; };
        const auto times=[&](float a){ for(float& q:c)q*=a; };
        if(u>.862f && v<.448f && c[0]>c[2]+12.f){
            // The sack: burlap. On him the picture is stretched, twice as far across as along.
            const float shade=light/92.f, warp=std::sin(px*1.05f),weft=std::sin(py*.52f+(int(px/6.f)&1)*3.14159f);
            const float worn=cloud(px/38.f,py/86.f);
            mix(158.f*shade,121.f*shade,78.f*shade,.72f);
            times((1.f+.10f*warp*weft+.05f*weft)*(.90f+.20f*worn)*(1.f+.05f*(noise(int(px/3.f),int(py/9.f))-.5f)));
            // The seam down its side: a groove, and thick stitches across it.
            const float seam=std::fabs(u-.9335f)*2048.f, along=py/34.f, t=along-std::floor(along);
            if(v>.135f){
                times(1.f-.30f*(1.f-soft(0.f,5.f,seam)));
                const float st=(1.f-soft(6.f,8.5f,seam))*soft(.22f,.30f,t)*(1.f-soft(.58f,.66f,t));
                times(1.f-.35f*(1.f-soft(6.f,10.f,seam))*soft(.60f,.66f,t)*(1.f-soft(.70f,.80f,t)));
                mix(226.f,205.f,160.f,st*.92f);
            }
            // A patch, sewn on a little askew.
            const float dx=(u-.9560f)*2048.f,dy=(v-.385f)*2048.f, a=dx+.055f*dy,b=dy-.42f*dx, ex=std::fabs(a)/27.f,ey=std::fabs(b)/66.f,edge=std::max(ex,ey);
            if(edge<1.22f){
                times(1.f-.38f*(1.f-soft(1.f,1.2f,edge))*soft(.98f,1.02f,edge));
                const float in=1.f-soft(.97f,1.01f,edge), check=((int(std::floor(a/9.f))+int(std::floor(b/22.f)))&1)?1.f:.80f, folds=.80f+.24f*shade;
                mix(74.f*check*folds,112.f*check*folds,56.f*check*folds,in);
                if(in>0.f)times(1.f+.07f*warp*weft);
                // stitches around it, over the edge
                const bool side=ex>ey; const float run=side?b/21.f:a/9.5f, q=run-std::floor(run), over=side?std::fabs(ex-.95f)*27.f/6.f:std::fabs(ey-.95f)*66.f/13.f;
                mix(238.f,222.f,182.f,.95f*(1.f-soft(.8f,1.15f,over))*soft(.20f,.32f,q)*(1.f-soft(.56f,.68f,q)));
            }
            // The rope at its neck.
            const float rope=(v-.1165f)*2048.f/11.f;
            if(std::fabs(rope)<1.5f){
                times(1.f-.45f*soft(1.f,1.12f,std::fabs(rope))*(1.f-soft(1.2f,1.5f,std::fabs(rope))));
                const float twist=.5f+.5f*std::sin(px*.42f+rope*1.5f), round=std::sqrt(std::max(0.f,1.f-rope*rope));
                mix((150.f+90.f*twist)*(.55f+.45f*round),(112.f+76.f*twist)*(.55f+.45f*round),(52.f+48.f*twist)*(.5f+.5f*round),std::fabs(rope)<1.f?.96f:0.f);
            }
        } else if(u>.545f && u<.866f && v>.752f && light<96.f && std::fabs(c[0]-c[1])<26.f){
            // The boots: worn leather, warmer, scuffed where it is lightest, a stitched edge at the top.
            const float worn=cloud(px/46.f,py/40.f)*.6f+cloud(px/13.f,py/12.f)*.4f, up=soft(34.f,70.f,light);
            const float lum=light*(1.10f+.50f*up);
            mix(lum*1.22f+9.f,lum*.93f+3.f,lum*.76f,.85f);
            times(.86f+.30f*worn);
            const float scuff=soft(.45f,1.f,cloud(px/34.f,py/15.f))*soft(.35f,.8f,worn);
            mix(142.f,108.f,80.f,.24f*scuff);
            const float line=std::fabs(v-.7815f)*2048.f,t=px/17.f-std::floor(px/17.f);
            times(1.f-.40f*(1.f-soft(4.f,7.f,line)));
            mix(196.f,160.f,112.f,.85f*(1.f-soft(2.f,3.6f,line))*soft(.18f,.28f,t)*(1.f-soft(.60f,.70f,t)));
        } else if(u>.575f && u<.64f && v>.436f && v<.51f && c[0]>88.f && c[1]>62.f && c[2]<c[1]*.72f){
            // The buckle: gold with a bright band across it.
            const float glint=std::exp(-std::pow((px*.55f+py-(1190.f*.55f+958.f))/15.f,2.f)),lum=light/115.f;
            mix(236.f*lum,184.f*lum,72.f*lum,.65f);
            mix(255.f,246.f,206.f,.80f*glint);
        } else if(light>(furry(u,v)?14.f:58.f) && std::fabs(c[0]-c[1])<16.f && std::fabs(c[2]-c[1])<18.f && !(u>.38f && u<.89f && v>.70f)){
            // Fur, beard and brows: warm white, its dark strokes softer.
            const float t=soft(18.f,196.f,light);
            mix(142.f+113.f*t,133.f+117.f*t,130.f+111.f*t,.80f);
        }
        for(int q=0;q<3;++q)p[q]=uint8_t(std::clamp(c[q],0.f,255.f));
    }
}
inline void FinishSuit(std::vector<uint8_t>& rgba,unsigned w,unsigned h){
    if(w<3 || h<3 || rgba.size()!=size_t(w)*h*4)return;
        // Keep baked shading and alpha. Restore fine edges in the diffuse map.
        const auto src=rgba;
        for(unsigned y=1;y<h-1;++y)for(unsigned x=1;x<w-1;++x){
            size_t p=4*(size_t(y)*w+x);
            int r=src[p],g=src[p+1],b=src[p+2];
            bool velvet=r>g*1.65 && r>b*1.55 && r>55 && abs(g-b)<36;
            bool cream=r>145 && abs(r-g)<22 && abs(b-g)<26;
            // Stagger the two halves of each knitted stitch. Midtones carry
            // the pattern, keeping the deep folds and bright trim smooth.
            const int column=int(x%12), row=int((y+6*(x/12%2)+abs(column-6))%12);
            constexpr int yarn[]={-7,-5,-2,1,4,6,5,3,1,0,-1,-4};
            const int knit=yarn[row]*std::clamp(std::min(r-55,245-r),0,60)/60;
            const int grain=int(((x*31u+y*97u)^(x*y*73u))%7)-3;
            for(int ch=0;ch<3;++ch){
                auto i=p+ch;
                int detail=4*src[i]-src[i-4]-src[i+4]-src[i-w*4]-src[i+w*4];
                // A soft fabric grain on the coat, warm reflected light on brass
                // and restrained highlights on the leather. The engine still lights the material.
                bool brass=r>110 && g>65 && g<r && b<g*.65;
                int tint=velvet?(ch==0?7:ch==1?-4:3):cream?(ch==0?4:ch==2?-5:1):0;
                if(velvet)tint+=grain/2+(r-125)/12+(ch==0?knit:knit/3);
                else if(cream)tint+=grain+(r-180)/10+std::clamp(detail/9,-4,4);
                else if(brass)tint+=ch==2?-4:std::max(0,(r-125)/6);
                else if(r<90 && b<90 && g<90)tint+=std::clamp(detail/12,-3,5);
                rgba[i]=uint8_t(std::clamp(int(src[i])+std::clamp(detail/7,-12,12)+tint,0,255));
            }
        }
        if(core::kDefinitive)FinishThings(rgba,w,h);
 }
}
