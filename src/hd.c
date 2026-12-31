#include "hd.h"
#include "hd_flares.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef _MSC_VER
    #pragma function(fmod)
#endif
#include "camera.h"
#include "dll/skiresrt.h"
#include "game.h"
#include "hud.h"
#include "object.h"
#include "online_game.h"
#include "psx_gpu.h"
#include "resource.h"
#include "road.h"
#include "vehicle.h"
#include "vid_psx_sampling.h"
#include "vid_shadow.h"

typedef enum HD_SHADER_KIND
{
    HD_SHADER_MODEL_COLOR,
    HD_SHADER_MODEL_TEXTURE,
    HD_SHADER_UI,
    HD_SHADER_BITMAP,
    HD_SHADER_TRANSITION,
    HD_SHADER_TERRAIN,
    HD_SHADER_ROAD,
    HD_SHADER_FLASH,
    HD_SHADER_MASK,
    HD_SHADER_BACKGROUND,
    HD_SHADER_SHADOW,
    HD_SHADER_FLARE_VISIBILITY,
    HD_SHADER_COPY,
    HD_SHADER_COUNT
} HD_SHADER_KIND;

static VID_SHADER *hd_shaders[HD_SHADER_COUNT];
static sint32 hd_shaders_ready;

enum
{
    HD_SHADOW_SIZE = 1024,
    HD_SHADOW_CARS = 8
};

static struct
{
    VID_TARGET *depth;
    VID_TEXTURE *records;
    MATRIXF projection[HD_SHADOW_CARS];
    const OBJECT *caster[HD_SHADOW_CARS];
    uint32 count;
    sint32 ready;
} hd_shadows;

#define HD_SHADOW_FRAGMENT \
    "uniform highp sampler2DArrayShadow uAux3;uniform highp sampler2D " \
    "uAux4;\n" VID_SHADOW_SAMPLING_GLSL "float hdShadowVisibility(){if(uDraw[26].x==0.0||uParams[0].w!=0.0)return " \
    "1.0;" \
    "vec4 v=vec4(vAtmospherePoint,1.0);vec4 " \
    "world=vec4(dot(uDraw[23],v),dot(uDraw[24],v),dot(uDraw[25],v),1.0);" \
    "float visibility=1.0;for(int " \
    "layer=0;layer<8;++layer){if(layer>=int(uDraw[26].z))break;" \
    "vec3 " \
    "p=vec3(dot(texelFetch(uAux4,ivec2(0,layer),0),world),dot(texelFetch(uAux4," \
    "ivec2(1,layer),0),world),dot(texelFetch(uAux4,ivec2(2,layer),0),world))*0." \
    "5+0.5;" \
    "vec2 gradient=vidShadowGradient(dFdx(p),dFdy(p));" \
    "if(p.z<=0.0||p.z>=1.0||any(lessThan(p.xy,vec2(0.002)))||any(greaterThan(p." \
    "xy,vec2(0.998))))continue;" \
    "p.z-=0.0006;float " \
    "value=vidShadowTent3Array(uAux3,p,float(layer),vec2(1.0/" \
    "1024.0),clamp(gradient,vec2(-0.1),vec2(0.1)));" \
    "float " \
    "edge=smoothstep(0.002,0.008,min(min(p.x,p.y),min(1.0-p.x,1.0-p.y)));" \
    "visibility=min(visibility,mix(1.0,value,edge));}" \
    "return 1.0-uDraw[26].x*(1.0-visibility);}\n"

static void hd_shadow_uniforms(float uniforms[27][4], const HD_MODEL_DRAW *draw)
{
    for (uint32 row = 0; row < 3; ++row)
    {
        memcpy(uniforms[23 + row], draw->shadow_world.m[row], sizeof(float) * 3);
        uniforms[23 + row][3] = draw->shadow_world.t[row];
    }
    uniforms[26][0] = draw->shadows && hd_shadows.ready ? 0.475f : 0;
    uniforms[26][1] = (float)draw->shadow_depth;
    uniforms[26][2] = (float)hd_shadows.count;
}

/* camera-space distance is radial for the rigid render camera */
#define HD_ATMOSPHERE_FRAGMENT \
    "uniform vec4 uDraw[28];in vec3 vAtmospherePoint;\n" HD_SHADOW_FRAGMENT "vec3 hdAtmosphere(vec3 " \
    "color){color*=hdShadowVisibility();if(uDraw[20].w==0.0)return color;\n" \
    "float distance=max(length(vAtmospherePoint),1.0);\n" \
    "vec2 " \
    "cue=clamp((uDraw[19].yw+uDraw[19].xz/distance)/" \
    "4096.0,vec2(0.0),vec2(1.0));if(uDraw[21].w!=0.0)cue.x*=cue.x;\n" \
    "if(uParams[0].w!=0.0)return color*(1.0-cue.x)*(1.0-cue.y);\n" \
    "return mix(mix(color,uDraw[20].rgb,cue.x),uDraw[21].rgb,cue.y);}\n"

static HD_ATMOSPHERE hd_world_atmosphere(VEC3F color, VEC3F horizon)
{
    HD_ATMOSPHERE fog = {0};
    fog.color = color;
    fog.horizon = horizon;
    /* one radial transition at the source far-fog distances, without a projection
   * clamp */
    fog.far_a = -5242880.0f * 4096;
    fog.far_b = 8192;
    fog.enabled = 1;
    return fog;
}

static void hd_atmosphere_uniforms(float uniforms[27][4], const HD_MODEL_DRAW *draw)
{
    const HD_ATMOSPHERE *fog = &draw->atmosphere;
    uniforms[19][0] = fog->near_a;
    uniforms[19][1] = fog->near_b;
    uniforms[19][2] = fog->far_a;
    uniforms[19][3] = fog->far_b;
    uniforms[20][0] = fog->color.x;
    uniforms[20][1] = fog->color.y;
    uniforms[20][2] = fog->color.z;
    uniforms[20][3] = (float)fog->enabled;
    uniforms[21][0] = fog->horizon.x;
    uniforms[21][1] = fog->horizon.y;
    uniforms[21][2] = fog->horizon.z;
    uniforms[21][3] = (float)fog->near_squared;
}

/* draw rows: view3, projection, depth/mode, light3, color3, ambient */
static const char hd_model_vertex_shader[] = "layout(location=0) in vec4 aPos;\n"
                                             "layout(location=1) in vec2 aUV;\n"
                                             "layout(location=2) in vec4 aColor;\n"
                                             "layout(location=3) in vec4 aNormal;\n"
                                             "layout(location=4) in vec4 aExtra;uniform sampler2D uAux0;uniform "
                                             "sampler2D uAux2;uniform highp usampler2D uAux1;\n"
                                             "layout(location=5) in uvec4 aTexture;\n"
                                             "layout(location=6) in uvec2 aRegion;\n"
                                             "flat out uvec4 vTexture;flat out uvec4 vRegion;\n"
                                             "uniform vec4 uDraw[28];uniform sampler2D uAux5;out vec3 "
                                             "vAtmospherePoint;\n"
                                             "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;\n"
                                             "float hdRatio(float a,float z){bool swap=abs(a)<abs(z);float d=swap?z:a;\n"
                                             "return d==0.0?-1.0:128.0*(swap?a:z)/d;}\n"
                                             "vec3 hdMotion(vec3 source,float id){if(uDraw[4].w==0.0)return source;\n"
                                             "ivec2 size=textureSize(uAux0,0),p=ivec2(int(id)%size.x,int(id)/size.x);\n"
                                             "return "
                                             "mix(texelFetch(uAux0,p,0).xyz,texelFetch(uAux0,p+ivec2(0,size.y/"
                                             "2),0).xyz,clamp(uDraw[4].y,0.0,1.0));}\n"
                                             "vec3 hdView(vec3 source){vec4 p=vec4(source*uDraw[3].w,1.0);return "
                                             "vec3(dot(uDraw[0],p),dot(uDraw[1],p),dot(uDraw[2],p));}\n"
                                             "vec4 hdClip(vec3 p){float n=uDraw[3].z,f=uDraw[4].x;return "
                                             "vec4(p.x*uDraw[3].x+p.z*uDraw[12].x,-p.y*uDraw[3].y+p.z*uDraw[12].y,p.z*("
                                             "f+n)/(f-n)-2.0*f*n/(f-n),p.z);}\n"
                                             "void main(){vAtmospherePoint=vec3(0.0);\n"
                                             "if(aNormal.w==3.0||aNormal.w==4.0){\n"
                                             "vAtmospherePoint=vec3(0.0);vColor=vec4(1.0);vUV=vec2(0.0);vDepth=0.0;vFog="
                                             "vec2(0.0);vTexture=uvec4(0u);vRegion=uvec4(0u,0u,1u,1u);\n"
                                             "gl_Position=vec4(0.0,0.0,-2.0,1.0);\n"
                                             "if((aNormal.w==4.0&&uDraw[7].w!=1.0)||(aNormal.w==3.0&&uDraw[7].w!=2.0))"
                                             "return;\n"
                                             "vec3 "
                                             "p=hdView(hdMotion(aPos.xyz,aExtra.z));if(p.z<uDraw[3].z||p.z>uDraw[4].x)"
                                             "return;\n"
                                             "vec2 projected=vec2(p.x*uDraw[3].x,-p.y*uDraw[3].y)/p.z+uDraw[12].xy;int "
                                             "lane=int(aExtra.w);\n"
                                             "vec2 signCorner=vec2((lane&1)==0?-1.0:1.0,(lane&2)==0?-1.0:1.0);\n"
                                             "if(aNormal.w==4.0){vec2 size=vec2(uDraw[5].w,uDraw[6].w);\n"
                                             "vec2 pixel=floor(vec2(uDraw[10].w,uDraw[11].w)*size);\n"
                                             "vec2 "
                                             "center=vec2((pixel.x+0.5)/size.x*2.0-1.0,1.0-(pixel.y+0.5)/size.y*2.0);\n"
                                             "p.z=max(uDraw[3].z,p.z-uDraw[12].w);gl_Position=hdClip(p);gl_Position.xy=("
                                             "center+signCorner/size)*gl_Position.w;return;}\n"
                                             "if(uDraw[27].y<0.5||texelFetch(uAux5,ivec2(int(uDraw[27].x),0),0).r<0.5)"
                                             "return;\n"
                                             "vec2 "
                                             "size=vec2(uDraw[8].w,uDraw[9].w),delta=projected*vec2(1.0,-1.0)*size*0.5;"
                                             "\n"
                                             "float distance=length(delta);vec2 "
                                             "direction=distance>0.000001?delta/distance:vec2(1.0,0.0);\n"
                                             "vec2 extent=(vec2(aRegion)-1.0)*0.5;vec2 along=signCorner*extent;\n"
                                             "vec2 "
                                             "point=delta*(aExtra.y/"
                                             "4096.0)+vec2(direction.x*along.x-direction.y*along.y,direction.y*along.x+"
                                             "direction.x*along.y);\n"
                                             "gl_Position=vec4(point/size*vec2(2.0,-2.0),0.0,1.0);\n"
                                             "vUV=(signCorner+1.0)*0.5*(vec2(aRegion)-1.0)+0.5;\n"
                                             "vTexture=aTexture;vRegion=uvec4(aTexture.w&255u,aTexture.w>>8,aRegion);"
                                             "return;}\n"
                                             "if(aNormal.w==2.0){vColor=aColor/"
                                             "255.0;vUV=vec2(0.0);vDepth=0.0;vFog=vec2(0.0);vTexture=uvec4(0u);vRegion="
                                             "uvec4(0u,0u,1u,1u);\n"
                                             "vec3 "
                                             "p=hdView(hdMotion(aPos.xyz,aExtra.z)),q=hdView(hdMotion(aNormal.xyz,"
                                             "aExtra.w));float nearZ=max(uDraw[3].z,uDraw[10].w);\n"
                                             "if(p.z<nearZ&&q.z<nearZ){gl_Position=vec4(0.0,0.0,-2.0,1.0);return;}\n"
                                             "if(p.z<nearZ)p=mix(p,q,(nearZ-p.z)/(q.z-p.z));\n"
                                             "if(q.z<nearZ)q=mix(q,p,(nearZ-q.z)/(p.z-q.z));\n"
                                             "vec4 a=hdClip(p),b=hdClip(q);vec2 "
                                             "size=max(vec2(uDraw[5].w,uDraw[6].w),vec2(1.0));\n"
                                             "vec2 delta=(b.xy/b.w-a.xy/a.w)*size;float length=length(delta);\n"
                                             "vec2 normal=length>0.000001?vec2(-delta.y,delta.x)/length:vec2(0.0,1.0);\n"
                                             "float width=uDraw[9].w>0.0?max(1.0,size.y/uDraw[9].w):1.0;\n"
                                             "int lane=int(aExtra.y);gl_Position=(lane&1)==0?a:b;\n"
                                             "gl_Position.xy+=normal*(((lane&2)==0)?width:-width)/size*gl_Position.w;\n"
                                             "if(length<=0.000001)gl_Position.x+=(((lane&1)==0)?-width:width)/"
                                             "size.x*gl_Position.w;\n"
                                             "vAtmospherePoint=(lane&1)==0?p:q;vDepth=gl_Position.w;return;}\n"
                                             "vec3 source=aPos.xyz;\n"
                                             "if(uDraw[4].w!=0.0){ivec2 size=textureSize(uAux0,0);int "
                                             "id=int(aExtra.z);\n"
                                             "ivec2 at=ivec2(id%size.x,id/size.x);\n"
                                             "source=mix(texelFetch(uAux0,at,0).xyz,texelFetch(uAux0,at+ivec2(0,size.y/"
                                             "2),0).xyz,clamp(uDraw[4].y,0.0,1.0));}\n"
                                             "vec4 local=vec4(source*uDraw[3].w,1.0);\n"
                                             "vec3 "
                                             "p=vec3(dot(uDraw[0],local),dot(uDraw[1],local),dot(uDraw[2],local));"
                                             "vAtmospherePoint=p;\n"
                                             "float nearZ=uDraw[3].z,farZ=uDraw[4].x;\n"
                                             "gl_Position=vec4(p.x*uDraw[3].x+p.z*uDraw[12].x,-p.y*uDraw[3].y+p.z*uDraw["
                                             "12].y,\n"
                                             "p.z*(farZ+nearZ)/(farZ-nearZ)-2.0*farZ*nearZ/(farZ-nearZ),p.z);\n"
                                             "if(uDraw[26].y>0.5)gl_Position=vec4(p,1.0);\n"
                                             "vec3 color=aColor.rgb/255.0;\n"
                                             "if(uDraw[12].z!=0.0&&aNormal.w==1.0){ivec2 dims=textureSize(uAux2,0);int "
                                             "id=int(aExtra.w);\n"
                                             "vec4 "
                                             "baked=texelFetch(uAux2,ivec2(id%dims.x,id/"
                                             "dims.x),0);if(baked.a>0.0)color=baked.rgb;}\n"
                                             "if(uDraw[4].z!=0.0&&aNormal.w!=0.0){\n"
                                             "vec3 n=aNormal.xyz/4096.0;\n"
                                             "vec3 "
                                             "light=max(vec3(dot(uDraw[5].xyz,n),dot(uDraw[6].xyz,n),dot(uDraw[7].xyz,n)"
                                             "),vec3(0.0));\n"
                                             "vec3 "
                                             "intensity=uDraw[11].xyz+vec3(dot(uDraw[8].xyz,light),dot(uDraw[9].xyz,"
                                             "light),dot(uDraw[10].xyz,light));\n"
                                             "color=clamp(color*max(intensity,vec3(0.0)),vec3(0.0),vec3(1.0));}\n"
                                             "vColor=vec4(color,aColor.a/255.0);vUV=aUV;vDepth=p.z;vFog=vec2(0.0);\n"
                                             "vTexture=aTexture;vRegion=uvec4(aTexture.w&255u,aTexture.w>>8,aRegion);\n"
                                             "if((aTexture.z&32u)!=0u){ivec2 dims=textureSize(uAux1,0);int "
                                             "id=int(aTexture.x)*2;\n"
                                             "uvec4 binding=texelFetch(uAux1,ivec2(id%dims.x,id/dims.x),0);\n"
                                             "uvec4 extent=texelFetch(uAux1,ivec2((id+1)%dims.x,(id+1)/dims.x),0);\n"
                                             "vTexture.x=binding.x|aTexture.y;vTexture.y=binding.y;vRegion=uvec4("
                                             "binding.zw,extent.xy); }\n"
                                             "if(int(aExtra.x)==12){vec3 n=aNormal.xyz/4096.0;\n"
                                             "vec3 "
                                             "normal=vec3(dot(uDraw[0].xyz,n),dot(uDraw[1].xyz,n),dot(uDraw[2].xyz,n));"
                                             "\n"
                                             "vec3 reflected=p+2.0*dot(p,normal)*normal;\n"
                                             "vec2 uv=vec2(128.0+hdRatio(reflected.x,reflected.z),\n"
                                             "float(vRegion.y)+max(aExtra.w-hdRatio(reflected.y,reflected.z),0.0));\n"
                                             "vUV=mod(uv,vec2(256.0))-vec2(vRegion.xy);}\n"
                                             "}\n";

static const char hd_model_color_fragment[] = HD_ATMOSPHERE_FRAGMENT "layout(location=1) out vec4 outputMask;void "
                                                                     "main(){outputMask=vec4(0.0);outColor=vec4(hdAtmosphere(vColor.rgb)*(1.0-"
                                                                     "uParams[0].z),vColor.a*(1.0-uParams[0].y));}\n";

VID_SHADER *hd_model_color_shader_create(void)
{
    return vid_shader_create(hd_model_vertex_shader, hd_model_color_fragment);
}

#define HD_TEXTURE_FRAGMENT \
    HD_ATMOSPHERE_FRAGMENT \
    "layout(location=1) out vec4 outputMask;\n" \
    "#ifdef HD_GROUND_PASS\nflat in vec4 vGround;flat in vec4 vFarFog;flat in " \
    "vec3 vFogBase,vFogHorizon;in vec3 vFogDelta;\n#endif\n" \
    "flat in uvec4 vTexture;flat in uvec4 vRegion;\n" \
    "#ifdef HD_TERRAIN_MIPS\nuniform highp sampler2DArray uAux5;\n#endif\n" \
    "uint vidPsxWord(ivec2 p){\n" \
    "uvec4 q=uvec4(round(texelFetch(uTex,p,0)*vec4(31.0,31.0,31.0,1.0)));\n" \
    "return q.r|(q.g<<5)|(q.b<<10)|(q.a<<15);}\n" VID_PSX_SAMPLING_GLSL "void main(){outputMask=vec4(0.0);\n" \
    "#ifdef HD_TERRAIN_MIPS\nvec2 tileSize=vec2(textureSize(uAux5,0).xy);vec2 " \
    "tileDx=dFdx(vUV)/tileSize,tileDy=dFdy(vUV)/tileSize;\n#endif\n" \
    "#ifdef HD_GROUND_PASS\nfloat " \
    "n=vGround.x,f=vGround.y;if(vDepth<n||vDepth>f)discard;\n" \
    "gl_FragDepth=f/(f-n)-f*n/((f-n)*max(vDepth+vGround.z,n))-vGround.w*(1.0/" \
    "16777216.0);\n" \
    "if(vFarFog.w>0.0){vec3 " \
    "base=clamp(vFogBase*vColor.rgb*(255.0/128.0),vec3(0.0),vec3(1.0));\n" \
    "outColor=vec4(hdAtmosphere(base),vColor.a*(1.0-uParams[0].y));return;}\n#" \
    "endif\n" \
    "if((vTexture.z&1u)==0u){outColor=vec4(hdAtmosphere(vColor.rgb)*(1.0-" \
    "uParams[0].z),vColor.a*(1.0-uParams[0].y));return;}\n" \
    "uint word;uint repeatAxes=(vTexture.z>>3)&3u;\n" \
    "vec4 " \
    "texel;if(uParams[0].w==1.0){word=VID_PSX_DECODE(vTexture.x,vTexture.y,VID_" \
    "PSX_ADDRESS(ivec2(floor(vUV)),ivec4(vRegion),repeatAxes));\n" \
    "texel=vec4(vidPsxFilterAdditive(vUV,vTexture.x,vTexture.y,ivec4(vRegion)," \
    "repeatAxes,uint(uParams[0].x)),1.0);\n" \
    "if(vidPsxColor(word,uint(uParams[0].x),false).a==0.0&&all(equal(texel.rgb," \
    "vec3(0.0))))discard;}\n" \
    "else " \
    "texel=vidPsxSample(vUV,vTexture.x,vTexture.y,ivec4(vRegion),repeatAxes,\n" \
    "uint(uParams[0].x),(vTexture.z&2u)!=0u,false,word);\n" \
    "if(texel.a==0.0)discard;\n" \
    "#ifdef HD_TERRAIN_MIPS\nif((vTexture.z&2u)!=0u){vec4 " \
    "filtered=textureGrad(uAux5,vec3(vUV/" \
    "tileSize,float(vTexture.w)),tileDx,tileDy);texel.rgb=filtered.a>0.000001?" \
    "filtered.rgb/filtered.a:vec3(0.0);}\n#endif\n" \
    "outputMask.r=(word&32768u)!=0u?1.0:0.0;\n" \
    "vec3 modulation=(vTexture.z&4u)!=0u?vec3(1.0):vColor.rgb*2.0;\n" \
    "outColor=vec4(hdAtmosphere(clamp(texel.rgb*modulation,vec3(0.0),vec3(1.0))" \
    ")*(1.0-uParams[0].z),vColor.a*(1.0-uParams[0].y));}\n"

static const char hd_model_shadow_fragment[] = "flat in uvec4 vTexture;flat in uvec4 vRegion;"
                                               "uint vidPsxWord(ivec2 p){uvec4 "
                                               "q=uvec4(round(texelFetch(uTex,p,0)*vec4(31.0,31.0,31.0,1.0)));return "
                                               "q.r|(q.g<<5)|(q.b<<10)|(q.a<<15);}" VID_PSX_SAMPLING_GLSL "void main(){if((vTexture.z&1u)!=0u){uint "
                                               "word=VID_PSX_DECODE(vTexture.x,vTexture.y,VID_PSX_ADDRESS(ivec2(floor(vUV)"
                                               "),ivec4(vRegion),(vTexture.z>>3)&3u));"
                                               "if(vidPsxColor(word,uint(uParams[0].x),false).a==0.0)discard;}outColor="
                                               "vec4(0.0);}";

static const char hd_model_texture_fragment[] = HD_TEXTURE_FRAGMENT;
static const char hd_ground_texture_fragment[] = "#define HD_GROUND_PASS\n" HD_TEXTURE_FRAGMENT;
static const char hd_terrain_texture_fragment[] = "#define HD_GROUND_PASS\n#define HD_TERRAIN_MIPS\n" HD_TEXTURE_FRAGMENT;
#undef HD_TEXTURE_FRAGMENT

VID_SHADER *hd_model_texture_shader_create(void)
{
    return vid_shader_create(hd_model_vertex_shader, hd_model_texture_fragment);
}

sint32 hd_vram_update(HD_VRAM *vram)
{
    uint32 version = gpu_vram_version(), index;
    uint16 *pixels;
    if (vram->image == NULL)
    {
        vram->image = vid_tex_create_fmt(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT, VID_RGBA5551);
        if (vram->image == NULL)
        {
            return 0;
        }
        vram->valid = 0;
    }
    if (vram->valid && vram->version == version)
    {
        return 1;
    }
    pixels = (uint16 *)vid_tex_data(vram->image);
    for (index = 0; index < GPU_VRAM_WIDTH * GPU_VRAM_HEIGHT; ++index)
    {
        uint32 word = VRAM[index];
        pixels[index] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | word >> 15);
    }
    vid_tex_commit(vram->image);
    vram->version = version;
    vram->valid = 1;
    return 1;
}

void hd_vram_free(HD_VRAM *vram)
{
    vid_tex_free(vram->image);
    memset(vram, 0, sizeof(*vram));
}

sint32 hd_model_primitive(const MODEL *model, uint32 offset, HD_MODEL_PRIMITIVE *primitive)
{
    uint32 bytes, format;
    const MODEL_SOURCE_PRIM *source;
    if (model->prims == NULL || offset > model->prim_bytes || sizeof(*source) > model->prim_bytes - offset || (offset & 3) != 0)
    {
        return -1;
    }
    source = (const MODEL_SOURCE_PRIM *)((const uint8 *)model->prims + offset);
    format = source->color.code >> 2 & 15;
    bytes = model_prim_formats[format].src_size;
    if (format == MODEL_BUILD_FT4_RUN)
    {
        bytes += (uint32)source->argument.run_count * sizeof(MODEL_SOURCE_RUN_ENTRY);
    }
    if (bytes > model->prim_bytes - offset)
    {
        return -1;
    }
    primitive->source = source;
    primitive->format = format;
    primitive->bytes = bytes;
    return 1;
}

sint32 hd_model_triangle(const MODEL *model, const HD_MODEL_PRIMITIVE *primitive, HD_MODEL_TRIANGLE *triangle)
{
    const MODEL_SOURCE_PRIM *source = primitive->source;
    uint32 format = primitive->format, lane;
    const RGBC *colors = NULL;
    const UV *uv = NULL;
    const MODEL_SOURCE_MULTI_INDEX *multi = (const MODEL_SOURCE_MULTI_INDEX *)source;
    HD_MODEL_TRIANGLE result = {0};
    HD_MODEL_PRIMITIVE checked;
    uintptr start = (uintptr)model->prims, address = (uintptr)source;
    if (address < start || address - start > model->prim_bytes || hd_model_primitive(model, (uint32)(address - start), &checked) < 0 || checked.format != format || checked.bytes != primitive->bytes)
    {
        return -1;
    }
    if (format == MODEL_BUILD_LINE_F2 || format == MODEL_BUILD_FT4_RUN || format == MODEL_BUILD_NONE)
    {
        return 0;
    }
    result.format = (uint8)format;
    result.lit = format == MODEL_BUILD_F3_SPECIAL || format == MODEL_BUILD_FT3_MATERIAL_SPECIAL || format == MODEL_BUILD_FT3_SPECIAL || format == MODEL_BUILD_G3_SPECIAL || format == MODEL_BUILD_GT3_MATERIAL_SPECIAL || format == MODEL_BUILD_GT3_SPECIAL;
    result.gouraud = format == MODEL_BUILD_GT3_MATERIAL || format == MODEL_BUILD_G3 || format == MODEL_BUILD_GT3 || format == MODEL_BUILD_G3_SPECIAL || format == MODEL_BUILD_GT3_MATERIAL_SPECIAL || format == MODEL_BUILD_GT3_SPECIAL;
    result.textured = format != MODEL_BUILD_F3 && format != MODEL_BUILD_G3 && format != MODEL_BUILD_F3_SPECIAL && format != MODEL_BUILD_G3_SPECIAL;
    if (format == MODEL_BUILD_GT3_MATERIAL || format == MODEL_BUILD_GT3)
    {
        colors = ((const MODEL_SOURCE_GT3 *)source)->colors;
    }
    else if (format == MODEL_BUILD_G3)
    {
        colors = ((const MODEL_SOURCE_G3 *)source)->colors;
    }
    if (result.textured)
    {
        if (format == MODEL_BUILD_GT3_MATERIAL_SPECIAL || format == MODEL_BUILD_GT3_SPECIAL)
        {
            const MODEL_SOURCE_MULTI_TEXTURED *textured = (const MODEL_SOURCE_MULTI_TEXTURED *)source;
            result.material = textured->material;
            uv = textured->uv;
        }
        else if (format == MODEL_BUILD_FT3_HEIGHT)
        {
            result.material = ((const MODEL_SOURCE_HEIGHT *)source)->material;
        }
        else
        {
            const MODEL_SOURCE_TEXTURED *textured = (const MODEL_SOURCE_TEXTURED *)source;
            result.material = textured->material;
            uv = textured->uv;
        }
    }
    for (lane = 0; lane < 3; ++lane)
    {
        uint32 offset = source->vertex[lane];
        const SVECTOR *position, *normal;
        const RGBC *color = lane != 0 && colors != NULL ? &colors[lane - 1] : &source->color;
        VID_VERTEX16 *vertex = &result.vertices[lane];
        if ((offset & 7) != 0 || offset / 8 >= model->vertex_count || model->vertices == NULL)
        {
            return -1;
        }
        position = &model->vertices[offset / 8];
        vertex->pos[0] = position->vx;
        vertex->pos[1] = position->vy;
        vertex->pos[2] = position->vz;
        vertex->pos[3] = 1;
        vertex->color[0] = color->r;
        vertex->color[1] = color->g;
        vertex->color[2] = color->b;
        vertex->color[3] = 255;
        vertex->extra[0] = (float)format;
        vertex->extra[1] = (float)(source->color.code & 3);
        vertex->extra[2] = (float)(source->vertex[lane] / 8);
        if (format == MODEL_BUILD_FT3_HEIGHT)
        {
            vertex->extra[3] = ((const MODEL_SOURCE_HEIGHT *)source)->height;
        }
        if (format == MODEL_BUILD_GT3 || format == MODEL_BUILD_FT3_SPECIAL || format == MODEL_BUILD_GT3_SPECIAL || format == MODEL_BUILD_FT3)
        {
            vertex->tex[0] = result.material & 0x3FFF;
            vertex->tex[1] = (result.material & 0xC000) >> 9;
            vertex->tex[2] = HD_TEXTURED | HD_FILTERED | HD_DYNAMIC_TEXTURE | ((source->color.code & 1) != 0 ? HD_RAW_TEXTURE : 0);
        }
        if (uv != NULL)
        {
            vertex->uv[0] = uv[lane].u;
            vertex->uv[1] = uv[lane].v;
        }
        if (result.lit || format == MODEL_BUILD_FT3_HEIGHT)
        {
            offset = format == MODEL_BUILD_G3_SPECIAL || format == MODEL_BUILD_GT3_MATERIAL_SPECIAL || format == MODEL_BUILD_GT3_SPECIAL || format == MODEL_BUILD_FT3_HEIGHT ? multi->extra_idx[lane] : source->argument.idx;
            if ((offset & 7) != 0 || offset / 8 >= model->n_count || model->ns == NULL)
            {
                return -1;
            }
            normal = &model->ns[offset / 8];
            vertex->n[0] = normal->vx;
            vertex->n[1] = normal->vy;
            vertex->n[2] = normal->vz;
            vertex->n[3] = result.lit;
        }
    }
    *triangle = result;
    return 1;
}

void hd_model_mesh_free(HD_MODEL_MESH *mesh)
{
    if (mesh != NULL)
    {
        vid_mesh_free(mesh->geometry);
        free(mesh->elements);
        free(mesh);
    }
}

static const TEXTURE *hd_model_direct_texture(const MODEL *model);

static sint32 hd_model_static_texture(const MODEL *model, const RESOURCE *resource, HD_MODEL_TRIANGLE *triangle)
{
    const TEXTURE *texture;
    uint32 index, lane;
    sint32 direct_page = 0;
    if (!triangle->textured || (triangle->vertices[0].tex[2] & HD_DYNAMIC_TEXTURE) != 0)
    {
        return 1;
    }
    if ((triangle->format == MODEL_BUILD_FT3_HEIGHT && (triangle->material & 0x3FFF) == 0x3FFF) || (triangle->format == MODEL_BUILD_FT3_UV && triangle->material == 0xFFFF))
    {
        texture = hd_model_direct_texture(model);
        if (texture == NULL)
            return 0;
        direct_page = 1;
    }
    else
    {
        index = (model->material_base + (triangle->material & 0x3FFF)) & 0xFFFF;
        if (resource == NULL || index >= resource->material_count || resource->materials == NULL)
        {
            return 0;
        }
        texture = &resource->materials[index];
    }
    if (((texture->page >> 7) & 3) > 2 || (!direct_page && (texture->ready == 0 || texture->width == 0 || texture->height == 0 || texture->uv.u + (uint32)texture->width > 256 || texture->uv.v + (uint32)texture->height > 256)))
    {
        return 0;
    }
    for (lane = 0; lane < 3; ++lane)
    {
        VID_VERTEX16 *vertex = &triangle->vertices[lane];
        vertex->tex[0] = texture->page | (triangle->material & 0xC000) >> 9;
        vertex->tex[1] = texture->clut;
        vertex->tex[2] = HD_TEXTURED | HD_FILTERED | (((uint32)vertex->extra[1] & 1) != 0 ? HD_RAW_TEXTURE : 0);
        vertex->tex[3] = texture->uv.uv;
        vertex->rect[0] = direct_page ? 256 : texture->width;
        vertex->rect[1] = direct_page ? 256 : texture->height;
    }
    return 1;
}

static sint32 hd_model_flare(const MODEL *model, const RESOURCE *resource, const MODEL_SOURCE_PRIM *source, VID_VERTEX16 *vertices, uint16 *pages)
{
    uint32 entry, lane, point = source->vertex[0] / 8;
    const MODEL_SOURCE_RUN_ENTRY *entries = (const MODEL_SOURCE_RUN_ENTRY *)(source + 1);
    static const uint32 quad[6] = {0, 1, 2, 1, 3, 2};
    if ((source->vertex[0] & 7) != 0 || model->vertices == NULL || point >= model->vertex_count)
        return 0;
    for (entry = 0; entry <= source->argument.run_count; ++entry)
    {
        HD_MODEL_TRIANGLE binding = {0};
        if (entry != 0)
        {
            binding.textured = 1;
            binding.material = entries[entry - 1].material & 0x3FFF;
            binding.vertices[0].extra[1] = 1;
            if (!hd_model_static_texture(model, resource, &binding))
                return 0;
            binding.vertices[0].tex[0] |= 32;
            binding.vertices[0].tex[2] |= HD_RAW_TEXTURE | HD_FILTERED;
            if (pages != NULL)
                pages[entry - 1] = binding.vertices[0].tex[0];
        }
        if (vertices == NULL)
            continue;
        for (lane = 0; lane < 6; ++lane)
        {
            VID_VERTEX16 vertex = binding.vertices[0];
            vertex.pos[0] = model->vertices[point].vx;
            vertex.pos[1] = model->vertices[point].vy;
            vertex.pos[2] = model->vertices[point].vz;
            vertex.n[3] = entry == 0 ? 4 : 3;
            vertex.extra[0] = MODEL_BUILD_FT4_RUN;
            vertex.extra[1] = entry == 0 ? 0 : (float)(sint16)entries[entry - 1].parameter;
            vertex.extra[2] = (float)point;
            vertex.extra[3] = (float)quad[lane];
            vertex.color[0] = vertex.color[1] = vertex.color[2] = vertex.color[3] = 255;
            vertices[entry * 6 + lane] = vertex;
        }
    }
    return 1;
}

static sint32 hd_model_line(const MODEL *model, const MODEL_SOURCE_PRIM *source, VID_VERTEX16 *vertices)
{
    uint32 lane, a = source->vertex[0] / 8, b = source->vertex[1] / 8;
    static const uint32 quad[6] = {0, 1, 2, 1, 3, 2};
    if ((source->vertex[0] & 7) != 0 || (source->vertex[1] & 7) != 0 || model->vertices == NULL || a >= model->vertex_count || b >= model->vertex_count)
        return 0;
    if (vertices == NULL)
        return 1;
    for (lane = 0; lane < 6; ++lane)
    {
        VID_VERTEX16 vertex = {0};
        vertex.pos[0] = model->vertices[a].vx;
        vertex.pos[1] = model->vertices[a].vy;
        vertex.pos[2] = model->vertices[a].vz;
        vertex.n[0] = model->vertices[b].vx;
        vertex.n[1] = model->vertices[b].vy;
        vertex.n[2] = model->vertices[b].vz;
        vertex.n[3] = 2;
        vertex.extra[0] = MODEL_BUILD_LINE_F2;
        vertex.extra[1] = (float)quad[lane];
        vertex.extra[2] = (float)a;
        vertex.extra[3] = (float)b;
        vertex.color[0] = source->color.r;
        vertex.color[1] = source->color.g;
        vertex.color[2] = source->color.b;
        vertex.color[3] = 255;
        vertices[lane] = vertex;
    }
    return 1;
}

HD_MODEL_MESH *hd_model_mesh_create(const MODEL *model, const RESOURCE *resource)
{
    HD_MODEL_MESH *mesh;
    HD_MODEL_TRIANGLE triangle;
    uint32 offset = 0, index, vertices = 0;
    VID_VERTEX16 *output;
    if (model->prim_count > 0xFFFFFFFF / 6)
    {
        return NULL;
    }
    mesh = calloc(1, sizeof(*mesh));
    if (mesh == NULL)
    {
        return NULL;
    }
    mesh->elements = calloc(model->prim_count, sizeof(*mesh->elements));
    if (model->prim_count != 0 && mesh->elements == NULL)
    {
        hd_model_mesh_free(mesh);
        return NULL;
    }
    for (index = 0; index < model->prim_count; ++index)
    {
        HD_MODEL_ELEMENT *element = &mesh->elements[index];
        sint32 decoded;
        if (hd_model_primitive(model, offset, &element->primitive) < 0)
        {
            hd_model_mesh_free(mesh);
            return NULL;
        }
        if (element->primitive.format == MODEL_BUILD_NONE)
        {
            break;
        }
        decoded = hd_model_triangle(model, &element->primitive, &triangle);
        if (decoded < 0)
        {
            hd_model_mesh_free(mesh);
            return NULL;
        }
        element->first = vertices;
        if (element->primitive.format == MODEL_BUILD_FT4_RUN)
        {
            uint32 count = ((uint32)element->primitive.source->argument.run_count + 1) * 6;
            if (count > 0xFFFFFFFF - vertices || !hd_model_flare(model, resource, element->primitive.source, NULL, NULL))
            {
                hd_model_mesh_free(mesh);
                return NULL;
            }
            element->count = count;
            vertices += count;
        }
        else if (element->primitive.format == MODEL_BUILD_LINE_F2)
        {
            if (!hd_model_line(model, element->primitive.source, NULL))
            {
                hd_model_mesh_free(mesh);
                return NULL;
            }
            element->count = 6;
            vertices += 6;
        }
        else if (decoded != 0)
        {
            element->count = 3;
            element->material = triangle.material;
            element->textured = triangle.textured;
            element->gouraud = triangle.gouraud;
            element->lit = triangle.lit;
            vertices += 3;
        }
        ++mesh->count;
        offset += element->primitive.bytes;
    }
    /* earlier coincident opaque faces are on top in the original head-linked OT
   */
    for (index = 0; index < mesh->count; ++index)
    {
        HD_MODEL_ELEMENT *element = &mesh->elements[index];
        const MODEL_SOURCE_PRIM *source = element->primitive.source;
        if (element->count != 3 || (source->color.code & 2) != 0)
            continue;
        for (uint32 next = index + 1; next < mesh->count; ++next)
        {
            const HD_MODEL_ELEMENT *other = &mesh->elements[next];
            const MODEL_SOURCE_PRIM *candidate = other->primitive.source;
            if (other->primitive.format == MODEL_BUILD_FT4_RUN)
                break;
            if (other->count != 3)
                continue;
            for (uint32 corner = 0; corner < 3; ++corner)
            {
                if (source->vertex[0] == candidate->vertex[corner] && source->vertex[1] == candidate->vertex[(corner + 1) % 3] && source->vertex[2] == candidate->vertex[(corner + 2) % 3])
                {
                    if ((candidate->color.code & 2) != 0)
                    {
                        element->ordered = 1;
                        element->overlay = 0;
                    }
                    else
                        element->overlay = 1;
                    break;
                }
            }
            if (element->ordered)
                break;
        }
        mesh->overlays += element->overlay;
        mesh->ordered += element->ordered;
    }
    if (vertices == 0)
    {
        return mesh;
    }
    mesh->geometry = vid_mesh_create_16(vertices);
    if (mesh->geometry == NULL)
    {
        hd_model_mesh_free(mesh);
        return NULL;
    }
    output = vid_mesh_data_16(mesh->geometry);
    for (index = 0; index < mesh->count; ++index)
    {
        HD_MODEL_ELEMENT *element = &mesh->elements[index];
        if (element->primitive.format == MODEL_BUILD_FT4_RUN)
        {
            if (!hd_model_flare(model, resource, element->primitive.source, output + element->first, NULL))
            {
                hd_model_mesh_free(mesh);
                return NULL;
            }
        }
        else if (element->primitive.format == MODEL_BUILD_LINE_F2)
        {
            if (!hd_model_line(model, element->primitive.source, output + element->first))
            {
                hd_model_mesh_free(mesh);
                return NULL;
            }
        }
        else if (element->count != 0)
        {
            if (hd_model_triangle(model, &element->primitive, &triangle) != 1 || !hd_model_static_texture(model, resource, &triangle))
            {
                hd_model_mesh_free(mesh);
                return NULL;
            }
            element->page = triangle.vertices[0].tex[0];
            for (uint32 lane = 0; lane < 3; ++lane)
            {
                if (element->lit)
                    triangle.vertices[lane].extra[3] = (float)(index * 3 + lane);
            }
            memcpy(output + element->first, triangle.vertices, sizeof(triangle.vertices));
        }
    }
    vid_mesh_commit(mesh->geometry);
    vid_mesh_static(mesh->geometry);
    return mesh;
}

void hd_model_motion_free(HD_MODEL_MOTION *motion)
{
    if (motion != NULL)
    {
        vid_tex_free(motion->image);
        free(motion->samples);
        free(motion);
    }
}

sint32 hd_model_motion_capture(HD_MODEL_MOTION *motion, const MODEL *model, sint32 reset)
{
    size_t bytes = (size_t)motion->count * sizeof(SVECTOR);
    SVECTOR *current = motion->samples + (size_t)motion->current * motion->count;
    SVECTOR *previous = motion->samples + (size_t)(1 - motion->current) * motion->count;
    if (model->vertex_count != motion->count || model->vertices == NULL)
    {
        return 0;
    }
    if (reset)
    {
        motion->dirty |= memcmp(current, model->vertices, bytes) != 0 || memcmp(previous, model->vertices, bytes) != 0;
        memcpy(current, model->vertices, bytes);
        memcpy(previous, model->vertices, bytes);
    }
    else
    {
        motion->dirty |= memcmp(current, previous, bytes) != 0 || memcmp(current, model->vertices, bytes) != 0;
        memcpy(previous, model->vertices, bytes);
        motion->current = 1 - motion->current;
    }
    return 1;
}

void hd_model_motion_upload(HD_MODEL_MOTION *motion)
{
    uint32 index, phase, width = motion->count < 256 ? motion->count : 256;
    uint32 rows = (motion->count - 1) / width + 1;
    float *output;
    if (!motion->dirty)
    {
        return;
    }
    output = (float *)vid_tex_data(motion->image);
    memset(output, 0, (size_t)width * rows * 2 * sizeof(float) * 4);
    for (phase = 0; phase < 2; ++phase)
    {
        const SVECTOR *samples = motion->samples + (size_t)(phase == 0 ? 1 - motion->current : motion->current) * motion->count;
        float *row = output + (size_t)phase * width * rows * 4;
        for (index = 0; index < motion->count; ++index)
        {
            row[index * 4] = (float)samples[index].vx;
            row[index * 4 + 1] = (float)samples[index].vy;
            row[index * 4 + 2] = (float)samples[index].vz;
            row[index * 4 + 3] = 1;
        }
    }
    vid_tex_commit(motion->image);
    motion->dirty = 0;
}

HD_MODEL_MOTION *hd_model_motion_create(const MODEL *model)
{
    HD_MODEL_MOTION *motion;
    uint32 width, rows;
    size_t bytes;
    if (model->vertex_count == 0 || model->vertices == NULL || model->vertex_count > (size_t)-1 / (sizeof(SVECTOR) * 2))
    {
        return NULL;
    }
    motion = calloc(1, sizeof(*motion));
    if (motion == NULL)
    {
        return NULL;
    }
    motion->count = model->vertex_count;
    bytes = (size_t)motion->count * sizeof(SVECTOR);
    motion->samples = malloc(bytes * 2);
    width = motion->count < 256 ? motion->count : 256;
    rows = (motion->count - 1) / width + 1;
    if (rows > (size_t)-1 / ((size_t)width * 2 * sizeof(float) * 4))
    {
        hd_model_motion_free(motion);
        return NULL;
    }
    motion->image = vid_tex_create_fmt(width, rows * 2, VID_RGBA32F);
    if (motion->samples == NULL || motion->image == NULL)
    {
        hd_model_motion_free(motion);
        return NULL;
    }
    memcpy(motion->samples, model->vertices, bytes);
    memcpy(motion->samples + motion->count, model->vertices, bytes);
    motion->dirty = 1;
    return motion;
}

void hd_model_materials_free(HD_MODEL_MATERIALS *materials)
{
    if (materials != NULL)
    {
        vid_tex_free(materials->image);
        free(materials->samples);
        free(materials);
    }
}

sint32 hd_model_materials_capture(HD_MODEL_MATERIALS *materials, const MODEL *model)
{
    uint32 index;
    if (materials->count != model->material_count || model->materials == NULL)
    {
        return 0;
    }
    for (index = 0; index < materials->count; ++index)
    {
        const TEXTURE *texture = model->materials[index];
        if (texture == NULL || texture->ready == 0 || texture->width == 0 || texture->height == 0 || texture->uv.u + (uint32)texture->width > 256 || texture->uv.v + (uint32)texture->height > 256 || ((texture->page >> 7) & 3) > 2)
        {
            return 0;
        }
    }
    for (index = 0; index < materials->count; ++index)
    {
        const TEXTURE *texture = model->materials[index];
        uint16 descriptor[8] = {texture->page, texture->clut, texture->uv.u, texture->uv.v, texture->width, texture->height, 0, 0};
        if (memcmp(materials->samples + index * 8, descriptor, sizeof(descriptor)) != 0)
        {
            memcpy(materials->samples + index * 8, descriptor, sizeof(descriptor));
            materials->dirty = 1;
        }
    }
    return 1;
}

void hd_model_materials_upload(HD_MODEL_MATERIALS *materials)
{
    uint32 texels = materials->count * 2, width = texels < 256 ? texels : 256;
    uint32 rows = (texels - 1) / width + 1;
    uint16 *output;
    if (!materials->dirty)
    {
        return;
    }
    output = (uint16 *)vid_tex_data(materials->image);
    memset(output, 0, (size_t)width * rows * sizeof(uint16) * 4);
    memcpy(output, materials->samples, (size_t)materials->count * sizeof(uint16) * 8);
    vid_tex_commit(materials->image);
    materials->dirty = 0;
}

HD_MODEL_MATERIALS *hd_model_materials_create(const MODEL *model)
{
    HD_MODEL_MATERIALS *materials;
    uint32 texels, width, rows;
    if (model->material_count == 0 || model->material_count > 0xFFFFFFFF / 2 || model->material_count > (size_t)-1 / (sizeof(uint16) * 8))
    {
        return NULL;
    }
    materials = calloc(1, sizeof(*materials));
    if (materials == NULL)
    {
        return NULL;
    }
    materials->count = model->material_count;
    materials->samples = calloc(materials->count, sizeof(uint16) * 8);
    texels = materials->count * 2;
    width = texels < 256 ? texels : 256;
    rows = (texels - 1) / width + 1;
    if (rows > (size_t)-1 / ((size_t)width * sizeof(uint16) * 4))
    {
        hd_model_materials_free(materials);
        return NULL;
    }
    materials->image = vid_tex_create_fmt(width, rows, VID_RGBA16UI);
    if (materials->samples == NULL || materials->image == NULL || !hd_model_materials_capture(materials, model))
    {
        hd_model_materials_free(materials);
        return NULL;
    }
    return materials;
}

typedef struct HD_MODEL_MATERIAL
{
    HD_MODEL_PASS pass;
    VID_TEXTURE *shadow, *visibility;
    float depth_bias;
    VID_MATERIAL *material;
    struct HD_MODEL_MATERIAL *next;
} HD_MODEL_MATERIAL;

typedef struct HD_FLARE_CACHE
{
    struct HD_FLARE_CACHE *next;
    const void *instance;
    uint32 primitive;
    uint32 slot[2];
    uint64 frame[2];
    uint16 pages[];
} HD_FLARE_CACHE;

struct HD_MODEL_STATE
{
    MODEL *owner;
    struct HD_MODEL_STATE *next, **back;
    const RESOURCE *resource;
    TEXTURE direct_texture;
    HD_MODEL_MESH *mesh;
    HD_MODEL_MOTION *motion;
    HD_MODEL_MATERIALS *materials;
    RGBC *baked_colors;
    VID_TEXTURE *baked_image;
    uint32 baked_width, baked_height;
    sint32 baked_dirty;
    HD_MODEL_MATERIAL *passes;
    HD_FLARE_CACHE *flares;
    uint64 capture_tick;
    sint32 captured;
};

static HD_MODEL_STATE *hd_models;

static const TEXTURE *hd_model_direct_texture(const MODEL *model)
{
    return model->hd != NULL ? &model->hd->direct_texture : NULL;
}

void hd_model_attach(MODEL *model, const RESOURCE *resource)
{
    XASSERT(model->hd == NULL);
    model->hd = calloc(1, sizeof(*model->hd));
    XASSERT(model->hd != NULL);
    model->hd->resource = resource;
    model->hd->direct_texture = fallback_tex;
    model->hd->owner = model;
    model->hd->next = hd_models;
    model->hd->back = &hd_models;
    if (hd_models != NULL)
        hd_models->back = &model->hd->next;
    hd_models = model->hd;
}

void hd_model_baked_color(MODEL *model, uint32 primitive, uint32 corner, const RGBC *color)
{
    HD_MODEL_STATE *state = model->hd;
    RGBC next;
    uint32 index;
    XASSERT(state != NULL && color != NULL && primitive < model->prim_count && corner < 3);
    if (state->baked_colors == NULL)
    {
        state->baked_width = model->prim_count * 3 < 256 ? model->prim_count * 3 : 256;
        state->baked_height = (model->prim_count * 3 + state->baked_width - 1) / state->baked_width;
        state->baked_colors = calloc(state->baked_width * state->baked_height, sizeof(*state->baked_colors));
        XASSERT(state->baked_colors != NULL);
        /* a late first bake changes the auxiliary binding for subsequent draws */
        while (state->passes != NULL)
        {
            HD_MODEL_MATERIAL *pass = state->passes;
            state->passes = pass->next;
            vid_mat_free(pass->material);
            free(pass);
        }
    }
    index = primitive * 3 + corner;
    next.rgbc = color->r | (uint32)color->g << 8 | (uint32)color->b << 16 | 0xFF000000;
    if (state->baked_colors[index].rgbc != next.rgbc)
    {
        state->baked_colors[index] = next;
        state->baked_dirty = 1;
    }
}

static sint32 hd_model_baked_upload(HD_MODEL_STATE *state)
{
    uint8 *pixels;
    if (state->baked_colors == NULL)
        return 1;
    if (state->baked_image == NULL)
    {
        state->baked_image = vid_tex_create_fmt(state->baked_width, state->baked_height, VID_RGBA8);
        if (state->baked_image == NULL)
            return 0;
    }
    if (!state->baked_dirty)
        return 1;
    pixels = vid_tex_data(state->baked_image);
    if (pixels == NULL)
        return 0;
    memcpy(pixels, state->baked_colors, state->baked_width * state->baked_height * sizeof(*state->baked_colors));
    vid_tex_commit(state->baked_image);
    state->baked_dirty = 0;
    return 1;
}

void hd_model_detach(MODEL *model)
{
    HD_MODEL_STATE *state = model->hd;
    if (state != NULL)
    {
        *state->back = state->next;
        if (state->next != NULL)
            state->next->back = state->back;
        while (state->passes != NULL)
        {
            HD_MODEL_MATERIAL *pass = state->passes;
            state->passes = pass->next;
            vid_mat_free(pass->material);
            free(pass);
        }
        while (state->flares != NULL)
        {
            HD_FLARE_CACHE *flare = state->flares;
            state->flares = flare->next;
            free(flare);
        }
        vid_tex_free(state->baked_image);
        free(state->baked_colors);
        hd_model_mesh_free(state->mesh);
        hd_model_motion_free(state->motion);
        hd_model_materials_free(state->materials);
        free(state);
        model->hd = NULL;
    }
}

sint32 hd_model_prepare(MODEL *model)
{
    HD_MODEL_STATE *state = model->hd;
    HD_MODEL_MESH *mesh;
    HD_MODEL_MOTION *motion = NULL;
    HD_MODEL_MATERIALS *materials = NULL;
    if (state == NULL)
    {
        return 0;
    }
    if (!hd_model_baked_upload(state))
        return 0;
    if (state->mesh != NULL)
    {
        return 1;
    }
    mesh = hd_model_mesh_create(model, state->resource);
    if (mesh == NULL)
    {
        return 0;
    }
    if (model->vertex_count != 0)
    {
        motion = hd_model_motion_create(model);
    }
    if (model->material_count != 0)
    {
        materials = hd_model_materials_create(model);
    }
    if ((model->vertex_count != 0 && motion == NULL) || (model->material_count != 0 && materials == NULL))
    {
        hd_model_mesh_free(mesh);
        hd_model_motion_free(motion);
        hd_model_materials_free(materials);
        return 0;
    }
    state->mesh = mesh;
    state->motion = motion;
    state->materials = materials;
    return 1;
}

sint32 hd_model_capture(MODEL *model, sint32 reset)
{
    HD_MODEL_STATE *state = model->hd;
    if (state == NULL || state->mesh == NULL)
    {
        return 0;
    }
    if (reset)
    {
        HD_FLARE_CACHE *flare;
        for (flare = state->flares; flare != NULL; flare = flare->next)
        {
            flare->frame[0] = flare->frame[1] = 0;
        }
    }
    if (state->motion != NULL && (state->motion->count != model->vertex_count || model->vertices == NULL))
    {
        return 0;
    }
    if (state->materials != NULL && !hd_model_materials_capture(state->materials, model))
    {
        return 0;
    }
    if (state->motion != NULL)
    {
        return hd_model_motion_capture(state->motion, model, reset);
    }
    return 1;
}

static sint32 hd_model_capture_tick(MODEL *model, uint64 tick, sint32 reset)
{
    HD_MODEL_STATE *state = model != NULL ? model->hd : NULL;
    if (state == NULL || state->mesh == NULL || (state->captured && state->capture_tick == tick && !reset))
    {
        return 1;
    }
    if (!hd_model_capture(model, reset))
    {
        return 0;
    }
    state->captured = 1;
    state->capture_tick = tick;
    return 1;
}

struct HD_GROUND_STATE
{
    GROUND_MODEL *owner;
    HD_GROUND_STATE *next, **back;
    HD_TRANSFORM transform;
    uint64 capture_tick;
};

static HD_GROUND_STATE *hd_grounds;

void hd_ground_detach(GROUND_MODEL *ground)
{
    HD_GROUND_STATE *state = ground != NULL ? ground->hd : NULL;
    if (state != NULL)
    {
        *state->back = state->next;
        if (state->next != NULL)
            state->next->back = state->back;
        ground->hd = NULL;
        free(state);
    }
}

static sint32 hd_ground_capture(OBJECT *object, uint64 tick, sint32 reset)
{
    GROUND_MODEL *ground;
    HD_GROUND_STATE *state;
    MATRIX matrix;
    if ((object->flags & 8) == 0 || object->slot.ground == NULL)
        return 1;
    ground = object->slot.ground;
    state = ground->hd;
    if (state != NULL && state->transform.valid && state->capture_tick == tick && !reset)
        return 1;
    if (!hd_model_capture_tick(ground->model, tick, reset) || !object_ground_snapshot(object, &matrix))
        return 0;
    if (state == NULL)
    {
        state = calloc(1, sizeof(*state));
        if (state == NULL)
            return 0;
        state->owner = ground;
        state->next = hd_grounds;
        state->back = &hd_grounds;
        if (hd_grounds != NULL)
            hd_grounds->back = &state->next;
        hd_grounds = ground->hd = state;
    }
    hd_transform_capture(&state->transform, &matrix, reset);
    state->capture_tick = tick;
    return 1;
}

sint32 hd_object_capture(OBJECT *object, uint64 tick, sint32 reset)
{
    OBJECT *child;
    if (object == NULL || (object->hd_transform.valid && object->hd_capture_tick == tick && !reset))
    {
        return 1;
    }
    reset |= !object->hd_transform.valid;
    if (!hd_model_capture_tick(object->model, tick, reset) || !hd_model_capture_tick(object->lod_model, tick, reset) || !hd_ground_capture(object, tick, reset))
    {
        return 0;
    }
    for (child = object->child; child != NULL; child = child->next)
    {
        if (!hd_object_capture(child, tick, reset))
        {
            return 0;
        }
    }
    object->hd_previous_extent = reset ? (float)object->extent : object->hd_current_extent;
    object->hd_current_extent = (float)object->extent;
    hd_transform_capture(&object->hd_transform, &object->matrix, reset);
#if USE_NET
    if (!reset && online_game_active() && object->net_id)
        online_game_smooth(object, object->hd_transform.current.source.t);
#endif
    object->hd_capture_tick = tick;
    return 1;
}

sint32 hd_list_capture(const OBJECT_LIST *list, uint64 tick, sint32 reset)
{
    const OBJECT_NODE *node;
    for (node = list->head.next; node != NULL && node->next != NULL; node = node->next)
    {
        if (!hd_object_capture(node->object, tick, reset))
        {
            return 0;
        }
    }
    return 1;
}

sint32 hd_tree_capture(const OBJECT_TREE *tree, uint64 tick, sint32 reset)
{
    if (tree == NULL || tree->kind >= 3)
    {
        return 1;
    }
    if (tree->kind == 0)
    {
        return hd_list_capture(&tree->objects, tick, reset);
    }
    return hd_tree_capture(tree->branch.child[0], tick, reset) && hd_tree_capture(tree->branch.child[1], tick, reset);
}

static void hd_pose_decode(HD_POSE *pose, const MATRIX *matrix, const QUATF *reference)
{
    MATRIXF basis = {0}, prior = {0};
    QUATF identity = {
        {0, 0, 0, 1}
    };
    VECTORF x, y, z;
    float projection;
    uint32 row, column, index;
    QuatMatrixf(reference != NULL ? reference : &identity, &prior);
    for (row = 0; row < 3; ++row)
    {
        pose->source.t[row] = (float)matrix->t[row];
        for (column = 0; column < 3; ++column)
        {
            pose->source.m[row][column] = (float)matrix->m[row][column] / 4096;
        }
    }
    x = (VECTORF){pose->source.m[0][0], pose->source.m[1][0], pose->source.m[2][0]};
    if (NormalizeVectorf(&x, &x) == 0)
    {
        x = (VECTORF){prior.m[0][0], prior.m[1][0], prior.m[2][0]};
    }
    y = (VECTORF){pose->source.m[0][1], pose->source.m[1][1], pose->source.m[2][1]};
    projection = x.vx * y.vx + x.vy * y.vy + x.vz * y.vz;
    y.vx -= x.vx * projection;
    y.vy -= x.vy * projection;
    y.vz -= x.vz * projection;
    if (NormalizeVectorf(&y, &y) == 0)
    {
        y = (VECTORF){prior.m[0][1], prior.m[1][1], prior.m[2][1]};
        projection = x.vx * y.vx + x.vy * y.vy + x.vz * y.vz;
        y.vx -= x.vx * projection;
        y.vy -= x.vy * projection;
        y.vz -= x.vz * projection;
        if (NormalizeVectorf(&y, &y) == 0)
        {
            y = fabsf(x.vx) <= fabsf(x.vy) && fabsf(x.vx) <= fabsf(x.vz) ? (VECTORF){1, 0, 0} : fabsf(x.vy) <= fabsf(x.vz) ? (VECTORF){0, 1, 0} : (VECTORF){0, 0, 1};
            projection = x.vx * y.vx + x.vy * y.vy + x.vz * y.vz;
            y.vx -= x.vx * projection;
            y.vy -= x.vy * projection;
            y.vz -= x.vz * projection;
            NormalizeVectorf(&y, &y);
        }
    }
    OuterProductf(&x, &y, &z);
    NormalizeVectorf(&z, &z);
    OuterProductf(&z, &x, &y);
    basis.m[0][0] = x.vx;
    basis.m[1][0] = x.vy;
    basis.m[2][0] = x.vz;
    basis.m[0][1] = y.vx;
    basis.m[1][1] = y.vy;
    basis.m[2][1] = y.vz;
    basis.m[0][2] = z.vx;
    basis.m[1][2] = z.vy;
    basis.m[2][2] = z.vz;
    MatrixQuatf(&basis, &pose->rotation);
    QuatMatrixf(&pose->rotation, &basis);
    /* retain the complete affine remainder, including reflection and shear */
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            pose->stretch[row][column] = 0;
            for (index = 0; index < 3; ++index)
            {
                pose->stretch[row][column] += basis.m[index][row] * pose->source.m[index][column];
            }
        }
    }
}

void hd_transform_reset(HD_TRANSFORM *transform)
{
    transform->valid = 0;
}

void hd_transform_capture(HD_TRANSFORM *transform, const MATRIX *matrix, sint32 reset)
{
    if (!transform->valid || reset)
    {
        hd_pose_decode(&transform->current, matrix, NULL);
        transform->previous = transform->current;
    }
    else
    {
        HD_POSE next;
        hd_pose_decode(&next, matrix, &transform->current.rotation);
        transform->previous = transform->current;
        if (memcmp(&next.source, &transform->current.source, sizeof(next.source)) != 0)
        {
            transform->current = next;
        }
    }
    transform->valid = 1;
}

sint32 hd_transform_read(const HD_TRANSFORM *transform, float fraction, MATRIXF *matrix)
{
    MATRIXF rotation = {0}, result = {0};
    QUATF orientation;
    uint32 row, column, index;
    if (!transform->valid)
    {
        return 0;
    }
    fraction = fminf(1, fmaxf(0, fraction));
    if (fraction == 0 || fraction == 1)
    {
        *matrix = fraction == 0 ? transform->previous.source : transform->current.source;
        return 1;
    }
    SlerpQuatf(&transform->previous.rotation, &transform->current.rotation, fraction, &orientation);
    QuatMatrixf(&orientation, &rotation);
    for (row = 0; row < 3; ++row)
    {
        result.t[row] = transform->previous.source.t[row] * (1 - fraction) + transform->current.source.t[row] * fraction;
        for (column = 0; column < 3; ++column)
        {
            for (index = 0; index < 3; ++index)
            {
                float stretch = transform->previous.stretch[index][column] * (1 - fraction) + transform->current.stretch[index][column] * fraction;
                result.m[row][column] += rotation.m[row][index] * stretch;
            }
        }
    }
    *matrix = result;
    return 1;
}

sint32 hd_object_world_matrix(const OBJECT *object, float fraction, MATRIXF *matrix)
{
    MATRIXF local, parent;
    OBJECT *owner;
    if (object == NULL || !hd_transform_read(&object->hd_transform, fraction, &local))
    {
        return 0;
    }
    owner = object_parent(object);
    if (owner == NULL)
    {
        *matrix = local;
        return 1;
    }
    if (!hd_object_world_matrix(owner, fraction, &parent))
    {
        return 0;
    }
    CompMatrixf(&parent, &local, matrix);
    return 1;
}

static sint32 hd_camera_pose(const OBJECT *object, float fraction, MATRIXF *pose)
{
    if (!hd_object_world_matrix(object, fraction, pose))
        return 0;
    if (object->type == &follow_camera_type)
    {
        const FOLLOW_CAMERA *camera = (const FOLLOW_CAMERA *)object;
        MATRIXF target;
#if USE_NET
        if (online_game_active() && camera->owner.object == NULL)
            return 1;
#endif
        if (!hd_object_world_matrix(camera->owner.object, fraction, &target))
            return 0;
        float x = target.t[0] - pose->t[0], y = target.t[1] - pose->t[1], z = target.t[2] - pose->t[2];
        float horizontal = hypotf(x, z);
        if (horizontal > 0 || y != 0)
        {
            VECTORF angles = {-atan2f(y, horizontal) + camera->pitch_offset * (6.28318530718f / 4096), atan2f(x, z), 0};
            /* derive render angles from the same interpolated target, without fixed
       * atan/table quantization */
            RotMatrixYXZf(&angles, pose);
        }
    }
    return 1;
}

sint32 hd_camera_view_matrix(const OBJECT *object, float fraction, MATRIXF *matrix)
{
    MATRIXF pose, result = {0};
    VECTORF position, translated;
    if (!hd_camera_pose(object, fraction, &pose))
    {
        return 0;
    }
    TransposeMatrixf(&pose, &result);
    position = (VECTORF){-pose.t[0], -pose.t[1], -pose.t[2]};
    ApplyMatrixf(&result, &position, &translated);
    result.t[0] = translated.vx;
    result.t[1] = translated.vy;
    result.t[2] = translated.vz;
    *matrix = result;
    return 1;
}

static VID_MATERIAL *hd_model_pass(HD_MODEL_STATE *state, const HD_MODEL_PASS *pass, const HD_MODEL_DRAW *draw)
{
    HD_MODEL_MATERIAL *entry;
    VID_MATERIAL_DATA *data;
    VID_TEXTURE *shadow = draw->shadows && hd_shadows.ready ? vid_target_texture(hd_shadows.depth) : NULL;
    for (entry = state->passes; entry != NULL; entry = entry->next)
    {
        const HD_MODEL_PASS *key = &entry->pass;
        if (entry->visibility == draw->flare_visibility && entry->depth_bias == draw->depth_bias && entry->shadow == shadow && key->shader == pass->shader && key->vram == pass->vram && key->blend == pass->blend && key->stp_class == pass->stp_class && key->depth_test == pass->depth_test && key->depth_write == pass->depth_write && key->cull == pass->cull && key->mask == pass->mask && key->surface_write == pass->surface_write && key->opacity == pass->opacity && key->intensity == pass->intensity)
        {
            return entry->material;
        }
    }
    entry = calloc(1, sizeof(*entry));
    if (entry == NULL)
    {
        return NULL;
    }
    entry->material = vid_mat_create();
    if (entry->material == NULL)
    {
        free(entry);
        return NULL;
    }
    entry->pass = *pass;
    entry->shadow = shadow;
    entry->depth_bias = draw->depth_bias;
    entry->visibility = draw->flare_visibility;
    data = vid_mat_data(entry->material);
    data->shader = pass->shader;
    data->texture = pass->vram;
    data->aux[0] = state->motion != NULL ? state->motion->image : NULL;
    data->aux[1] = state->materials != NULL ? state->materials->image : NULL;
    data->aux[2] = state->baked_image;
    data->aux[5] = draw->flare_visibility;
    data->aux[3] = shadow;
    data->aux[4] = shadow != NULL ? hd_shadows.records : NULL;
    data->blend = pass->blend;
    data->depth_test = pass->depth_test;
    data->depth_bias_units = draw->depth_bias;
    data->depth_write = pass->depth_write;
    data->cull = pass->cull;
    data->params[0] = (float)pass->stp_class;
    data->mask = pass->mask;
    data->surface_write = pass->surface_write;
    data->params[1] = 1 - pass->opacity;
    data->params[2] = 1 - pass->intensity;
    data->params[3] = pass->blend == VID_BLEND_ADD ? 1 : pass->blend == VID_BLEND_SUBTRACT ? 2 : 0;
    vid_mat_commit(entry->material);
    entry->next = state->passes;
    state->passes = entry;
    return entry->material;
}

static sint32 hd_model_submit_vertices(MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_PASS *pass, uint32 first, uint32 count)
{
    HD_MODEL_STATE *state;
    VID_MATERIAL *material;
    float uniforms[28][4] = {
        {0},
    };
    uint32 row, column;
    if (pass->shader == NULL || pass->stp_class > 2 || pass->cull > 2 || !(pass->opacity >= 0 && pass->opacity <= 1 && pass->intensity >= 0 && pass->intensity <= 1) || !(draw->near_z > 0 && draw->far_z > draw->near_z && draw->focal_x > 0 && draw->focal_y > 0) || model->scale > 16 || !hd_model_prepare(model))
    {
        return 0;
    }
    state = model->hd;
    if (count == 0)
    {
        return 1;
    }
    if (state->motion != NULL)
        hd_model_motion_upload(state->motion);
    if (state->materials != NULL)
        hd_model_materials_upload(state->materials);
    material = hd_model_pass(state, pass, draw);
    if (material == NULL)
    {
        return 0;
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            uniforms[row][column] = draw->view.m[row][column];
            uniforms[row + 5][column] = draw->light.m[row][column];
            uniforms[row + 8][column] = draw->color.m[row][column];
        }
        uniforms[row][3] = draw->view.t[row];
    }
    uniforms[3][0] = draw->focal_x;
    uniforms[3][1] = draw->focal_y;
    uniforms[3][2] = draw->near_z;
    uniforms[3][3] = ldexpf(1, 16 - (sint32)model->scale);
    uniforms[4][0] = draw->far_z;
    uniforms[4][1] = fminf(1, fmaxf(0, draw->fraction));
    uniforms[4][2] = (model->flags & 4) == 0;
    uniforms[4][3] = state->motion != NULL;
    uniforms[11][0] = draw->ambient.x;
    uniforms[11][1] = draw->ambient.y;
    uniforms[11][2] = draw->ambient.z;
    uniforms[5][3] = draw->viewport_width;
    uniforms[6][3] = draw->viewport_height;
    uniforms[7][3] = (float)draw->flare_mode;
    uniforms[8][3] = draw->viewport_height > 0 ? draw->logical_height * draw->viewport_width / draw->viewport_height : 0;
    uniforms[9][3] = draw->logical_height;
    uniforms[10][3] = draw->flare_mode != 0 ? draw->flare_sample_x : draw->line_near_z;
    uniforms[11][3] = draw->flare_sample_y;
    uniforms[12][0] = draw->center_x;
    uniforms[12][1] = draw->center_y;
    uniforms[12][2] = state->baked_image != NULL && (model->flags & 4) != 0;
    /* source flare markers precede their emitter by eight 2048-unit OT buckets */
    uniforms[12][3] = 8 * 2048;
    hd_atmosphere_uniforms(uniforms, draw);
    if (draw->flare_mode != 0 || (model->flags & 2) != 0)
        uniforms[20][3] = 0;
    hd_shadow_uniforms(uniforms, draw);
    uniforms[27][0] = (float)draw->flare_slot;
    uniforms[27][1] = (float)draw->flare_ready;
    vid_uniforms(&uniforms[0][0], 28);
    vid_pass(material);
    return vid_submit(state->mesh->geometry, NULL, first, count);
}

sint32 hd_model_submit(MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_PASS *pass, uint32 first, uint32 count)
{
    HD_MODEL_STATE *state;
    uint32 index, vertices = 0;
    if (!hd_model_prepare(model))
        return 0;
    state = model->hd;
    if (first > state->mesh->count || count > state->mesh->count - first)
        return 0;
    if (count == 0)
        return 1;
    for (index = first; index < first + count; ++index)
    {
        const HD_MODEL_ELEMENT *element = &state->mesh->elements[index];
        if (element->count == 0 || element->primitive.format == MODEL_BUILD_FT4_RUN)
            return 0;
        if (element->primitive.format == MODEL_BUILD_LINE_F2 && (!(draw->viewport_width > 0 && draw->viewport_height > 0) || !isfinite(draw->viewport_width) || !isfinite(draw->viewport_height)))
            return 0;
        vertices += element->count;
    }
    return hd_model_submit_vertices(model, draw, pass, state->mesh->elements[first].first, vertices);
}

typedef struct HD_BLEND_COMMAND
{
    MODEL *model;
    HD_MODEL_DRAW draw;
    HD_MODEL_PASS pass;
    uint32 primitive, sequence, clear_surface;
    float depth;
} HD_BLEND_COMMAND;

struct HD_BLEND_QUEUE
{
    HD_BLEND_COMMAND *commands;
    uint32 count, capacity;
};

static sint32 hd_blend_queue(HD_BLEND_QUEUE *queue, MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_PASS *pass, uint32 primitive, uint32 clear_surface)
{
    const HD_MODEL_ELEMENT *element = &model->hd->mesh->elements[primitive];
    uint32 corners = element->primitive.format == MODEL_BUILD_LINE_F2 ? 2 : 3;
    float fraction = fminf(1, fmaxf(0, draw->fraction)), depth = 0;
    float scale = ldexpf(1, 16 - (sint32)model->scale);
    if (queue->count == queue->capacity)
    {
        uint32 capacity = queue->capacity != 0 ? queue->capacity * 2 : 64;
        if (capacity < queue->capacity || capacity > (size_t)-1 / sizeof(*queue->commands))
            return 0;
        HD_BLEND_COMMAND *commands = realloc(queue->commands, (size_t)capacity * sizeof(*commands));
        if (commands == NULL)
            return 0;
        queue->commands = commands;
        queue->capacity = capacity;
    }
    uint32 start = 0;
    for (uint32 corner = 1; corner < corners; ++corner)
    {
        if (element->primitive.source->vertex[corner] < element->primitive.source->vertex[start])
            start = corner;
    }
    /* coincident cyclic faces must accumulate identical depths before the
   * source-order tie break */
    for (uint32 corner = 0; corner < corners; ++corner)
    {
        uint32 vertex = element->primitive.source->vertex[(start + corner) % corners] / 8;
        const HD_MODEL_MOTION *motion = model->hd->motion;
        const SVECTOR *current = motion != NULL ? motion->samples + (size_t)motion->current * motion->count + vertex : model->vertices + vertex;
        const SVECTOR *previous = motion != NULL ? motion->samples + (size_t)(1 - motion->current) * motion->count + vertex : current;
        float x = previous->vx + (current->vx - previous->vx) * fraction;
        float y = previous->vy + (current->vy - previous->vy) * fraction;
        float z = previous->vz + (current->vz - previous->vz) * fraction;
        depth += (draw->view.m[2][0] * x + draw->view.m[2][1] * y + draw->view.m[2][2] * z) * scale + draw->view.t[2];
    }
    HD_BLEND_COMMAND *command = &queue->commands[queue->count];
    *command = (HD_BLEND_COMMAND){model, *draw, *pass, primitive, queue->count, clear_surface, ((model->flags & 2) != 0 ? 0 : depth / corners) + (sint16)model->render_flags * 2048.0f};
    ++queue->count;
    return 1;
}

static int hd_blend_compare(const void *left, const void *right)
{
    const HD_BLEND_COMMAND *a = left, *b = right;
    if (a->depth != b->depth)
        return a->depth > b->depth ? -1 : 1;
    return a->sequence > b->sequence ? -1 : a->sequence < b->sequence;
}

static sint32 hd_blend_draw(HD_BLEND_QUEUE *queue)
{
    if (queue->count > 1)
        qsortPSX(queue->commands, queue->count, sizeof(*queue->commands), hd_blend_compare);
    for (uint32 index = 0; index < queue->count; ++index)
    {
        HD_BLEND_COMMAND *command = &queue->commands[index];
        if (!hd_model_submit(command->model, &command->draw, &command->pass, command->primitive, 1))
            return 0;
        if (command->clear_surface)
        {
            HD_MODEL_PASS pass = command->pass;
            pass.blend = VID_BLEND_NONE;
            pass.surface_write = VID_SURFACE_ONLY;
            if (!hd_model_submit(command->model, &command->draw, &pass, command->primitive, 1))
                return 0;
        }
    }
    queue->count = 0;
    return 1;
}

static sint32 hd_model_render_layer(MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render, uint32 first, uint32 count, uint32 overlay)
{
    HD_MODEL_STATE *state;
    uint32 cursor;
    if (!hd_model_prepare(model))
    {
        return 0;
    }
    state = model->hd;
    if (first > state->mesh->count || count > state->mesh->count - first)
    {
        return 0;
    }
    for (cursor = 0; cursor < count; ++cursor)
    {
        uint32 index = overlay ? first + count - 1 - cursor : first + cursor;
        const HD_MODEL_ELEMENT *element = &state->mesh->elements[index];
        HD_MODEL_PASS pass = {0};
        uint32 semi = element->primitive.source->color.code & 2;
        uint32 page = element->textured ? element->page : render->page;
        uint32 run = 1;
        uint32 line = element->primitive.format == MODEL_BUILD_LINE_F2;
        if (element->overlay != overlay)
            continue;
        if (element->primitive.format == MODEL_BUILD_FT4_RUN)
            return 0;
        if (semi && element->textured && (element->primitive.format == MODEL_BUILD_GT3 || element->primitive.format == MODEL_BUILD_FT3_SPECIAL || element->primitive.format == MODEL_BUILD_GT3_SPECIAL || element->primitive.format == MODEL_BUILD_FT3))
        {
            uint32 slot = element->material & 0x3FFF;
            if (state->materials == NULL || slot >= state->materials->count)
            {
                return 0;
            }
            page = state->materials->samples[slot * 8] | (element->material & 0xC000) >> 9;
        }
        if (!semi && !overlay && !element->ordered)
        {
            while (index + run < first + count)
            {
                const HD_MODEL_ELEMENT *next = &state->mesh->elements[index + run];
                if (next->overlay || next->ordered || next->count == 0 || next->primitive.format == MODEL_BUILD_FT4_RUN || next->textured != element->textured || (next->primitive.source->color.code & 2) != 0 || (next->primitive.format == MODEL_BUILD_LINE_F2) != line)
                {
                    break;
                }
                ++run;
            }
        }
        pass.shader = element->textured ? render->textured : render->color;
        pass.vram = element->textured ? render->vram : NULL;
        pass.depth_test = render->depth_test;
        pass.depth_write = render->depth_write;
        pass.cull = line ? 0 : render->cull;
        pass.opacity = pass.intensity = 1;
        pass.mask = render->output_mask ? VID_MASK_WRITE_CLEAR : 0;
        pass.surface_write = render->output_mask ? VID_SURFACE_WITH_COLOR : VID_SURFACE_NONE;
        if (element->ordered && render->blended != NULL)
        {
            if (!hd_blend_queue(render->blended, model, draw, &pass, index, 0))
                return 0;
            continue;
        }
        if (semi && element->textured)
        {
            /* finish this primitive's opaque texels before its disjoint STP
       * contribution */
            pass.stp_class = 1;
            if (!hd_model_submit(model, draw, &pass, index, run))
            {
                return 0;
            }
            pass.stp_class = 2;
            pass.mask = render->output_mask ? VID_MASK_WRITE_SET : 0;
        }
        if (semi)
        {
            pass.surface_write = VID_SURFACE_NONE;
            pass.depth_write = 0;
            switch ((page >> 5) & 3)
            {
                case 0:
                    pass.blend = VID_BLEND_ALPHA;
                    pass.opacity = 0.5f;
                    break;
                case 1:
                    pass.blend = VID_BLEND_ADD;
                    break;
                case 2:
                    pass.blend = VID_BLEND_SUBTRACT;
                    break;
                case 3:
                    pass.blend = VID_BLEND_ADD;
                    pass.intensity = 0.25f;
                    break;
            }
        }
        if (semi && render->blended != NULL)
        {
            if (!hd_blend_queue(render->blended, model, draw, &pass, index, render->output_mask && !element->textured))
                return 0;
            continue;
        }
        if (!hd_model_submit(model, draw, &pass, index, run))
        {
            return 0;
        }
        if (render->output_mask && semi && !element->textured)
        {
            pass.blend = VID_BLEND_NONE;
            pass.surface_write = VID_SURFACE_ONLY;
            if (!hd_model_submit(model, draw, &pass, index, run))
                return 0;
        }
        cursor += run - 1;
    }
    return 1;
}

sint32 hd_model_render(MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render, uint32 first, uint32 count)
{
    HD_BLEND_QUEUE local = {0};
    HD_MODEL_RENDER selected = *render;
    if (!hd_model_prepare(model))
        return 0;
    if (selected.blended == NULL && model->hd->mesh->ordered != 0)
        selected.blended = &local;
    sint32 valid = hd_model_render_layer(model, draw, &selected, first, count, 0);
    if (valid && model->hd->mesh->overlays != 0)
        valid = hd_model_render_layer(model, draw, &selected, first, count, 1);
    if (valid && selected.blended == &local)
        valid = hd_blend_draw(&local);
    free(local.commands);
    return valid;
}

static const char hd_ui_vertex_shader[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;\n"
                                          "layout(location=2) in vec4 aColor;layout(location=4) in float aAlpha;\n"
                                          "layout(location=5) in uvec4 aTexture;layout(location=6) in uvec2 "
                                          "aWindow;\n"
                                          "uniform vec4 uDraw[3];out vec2 vUV;out vec4 vColor;out float vDepth;out "
                                          "vec2 vFog;\n"
                                          "out vec2 vPoint;flat out uvec4 vTexture;flat out uint vWindow;\n"
                                          "void main(){vPoint=aPos.xy;vec2 "
                                          "p=(aPos.xy+uDraw[0].xy+vec2(aPos.z*uDraw[2].x,0.0))*uDraw[0].zw;\n"
                                          "gl_Position=vec4(p.x-1.0,1.0-p.y,0.0,1.0);vUV=aUV;\n"
                                          "vColor=vec4(aColor.rgb/255.0,aAlpha);vTexture=aTexture;\n"
                                          "vWindow=aWindow.x|(aWindow.y<<16);vDepth=0.0;vFog=vec2(0.0);}\n";

static const char hd_ui_fragment_shader[] = "uniform vec4 uDraw[3];in vec2 vPoint;flat in uvec4 vTexture;flat in uint "
                                            "vWindow;\n"
                                            "uint vidPsxWord(ivec2 p){uvec4 "
                                            "q=uvec4(round(texelFetch(uTex,p,0)*vec4(31.0,31.0,31.0,1.0)));\n"
                                            "return q.r|(q.g<<5)|(q.b<<10)|(q.a<<15);}\n" VID_PSX_SAMPLING_GLSL "void "
                                            "main(){if(any(lessThan(vPoint,uDraw[1].xy))||any(greaterThanEqual(vPoint,"
                                            "uDraw[1].zw)))discard;\n"
                                            "vec3 color=vColor.rgb;if((vTexture.z&1u)!=0u){\n"
                                            "uvec2 mask=(uvec2(vWindow,vWindow>>5)&31u)<<3;\n"
                                            "uvec2 off=(uvec2(vWindow>>10,vWindow>>15)&31u)<<3;\n"
                                            "uvec2 pixel=(uvec2(ivec2(floor(vUV)))&~mask)|(off&mask);\n"
                                            "vec4 "
                                            "texel=vidPsxColor(vidPsxDecode(vTexture.x,vTexture.y,ivec2(pixel)),uint("
                                            "uParams[0].x),false);\n"
                                            "if(texel.a==0.0)discard;color=texel.rgb*((vTexture.z&4u)!=0u?vec3(1.0):"
                                            "vColor.rgb*2.0);}\n"
                                            "outColor=vec4(clamp(color,vec3(0.0),vec3(1.0))*(1.0-uParams[0].z),vColor."
                                            "a*(1.0-uParams[0].y));}\n";

struct HD_BITMAP
{
    HD_BITMAP *next, **back;
    VID_TEXTURE *pixels;
    VID_GEOMETRY *geometry;
    VID_SHADER *shader;
    VID_MATERIAL *material;
    uint16 *native;
    uint32 width, height;
};

static HD_BITMAP *hd_bitmaps;
static void hd_game_free(void);

void hd_bitmap_free(HD_BITMAP *image)
{
    if (image == NULL)
        return;
    if (image->back != NULL)
    {
        *image->back = image->next;
        if (image->next != NULL)
            image->next->back = image->back;
    }
    vid_mat_free(image->material);
    vid_mesh_free(image->geometry);
    vid_tex_free(image->pixels);
    free(image->native);
    free(image);
}

static sint32 hd_bitmap_output(void *context, const PSX_RECT *rect, const void *source, uint32 bytes)
{
    HD_BITMAP *image = context;
    uint16 *pixels;
    uint32 x, y;
    size_t required;
    if (rect == NULL || source == NULL || rect->x < 0 || rect->y < 0 || rect->w <= 0 || rect->h <= 0 || (uint32)rect->x > image->width || (uint32)rect->y > image->height || (uint32)rect->w > image->width - rect->x || (uint32)rect->h > image->height - rect->y)
        return -1;
    required = (size_t)rect->w * rect->h * sizeof(uint16);
    if (required > bytes)
        return -1;
    pixels = (uint16 *)vid_tex_data(image->pixels);
    if (pixels == NULL)
        return -1;
    for (y = 0; y < (uint32)rect->h; ++y)
    {
        for (x = 0; x < (uint32)rect->w; ++x)
        {
            uint16 word;
            memcpy(&word, (const uint8 *)source + ((size_t)y * rect->w + x) * sizeof(word), sizeof(word));
            image->native[(rect->y + y) * image->width + rect->x + x] = word;
            pixels[(rect->y + y) * image->width + rect->x + x] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | 1);
        }
    }
    return 0;
}

static const char hd_bitmap_vertex_shader[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;"
                                              "uniform vec4 uDraw[2];out vec2 vUV;out vec4 vColor;out float vDepth;out "
                                              "vec2 vFog;"
                                              "void main(){vec2 "
                                              "p=(uDraw[0].xy+aPos.xy*uDraw[0].zw+uDraw[1].xy)*uDraw[1].zw;"
                                              "gl_Position=vec4(p.x*2.0-1.0,1.0-p.y*2.0,0.0,1.0);vUV=aUV;vColor=vec4(1.0)"
                                              ";vDepth=0.0;vFog=vec2(0.0);}";

static HD_BITMAP *hd_bitmap_create(uint32 width, uint32 height)
{
    static const float points[6][2] = {
        {0, 0},
        {1, 0},
        {0, 1},
        {1, 0},
        {1, 1},
        {0, 1},
    };
    HD_BITMAP *image;
    VID_VERTEX *vertices;
    VID_MATERIAL_DATA *material;
    uint32 index;
    image = calloc(1, sizeof(*image));
    if (image == NULL)
        return NULL;
    image->width = width;
    image->height = height;
    image->native = calloc(1, (size_t)width * height * sizeof(uint16));
    image->pixels = vid_tex_create_fmt(width, height, VID_RGBA5551);
    image->geometry = vid_mesh_create(6);
    image->material = vid_mat_create();
    image->shader = hd_shaders[HD_SHADER_BITMAP];
    if (image->native == NULL || image->pixels == NULL || image->geometry == NULL || image->material == NULL || image->shader == NULL)
        goto fail;
    vertices = vid_mesh_data(image->geometry);
    if (vertices == NULL)
        goto fail;
    for (index = 0; index < 6; ++index)
    {
        vertices[index] = (VID_VERTEX){0};
        vertices[index].pos[0] = vertices[index].uv[0] = points[index][0];
        vertices[index].pos[1] = vertices[index].uv[1] = points[index][1];
        vertices[index].pos[3] = 1;
    }
    vid_mesh_commit(image->geometry);
    vid_mesh_static(image->geometry);
    material = vid_mat_data(image->material);
    material->texture = image->pixels;
    material->shader = image->shader;
    vid_mat_commit(image->material);
    image->next = hd_bitmaps;
    image->back = &hd_bitmaps;
    if (hd_bitmaps != NULL)
        hd_bitmaps->back = &image->next;
    hd_bitmaps = image;
    xport_set_cleanup(hd_game_free);
    return image;
fail:
    hd_bitmap_free(image);
    return NULL;
}

HD_BITMAP *hd_bitmap_decode(const void *asset, uint32 bytes, uint32 width, uint32 height, uint32 flags)
{
    HD_BITMAP *image;
    PSX_RECT source;
    sint32 result;
    if (asset == NULL || bytes < 12 || ((uintptr)asset & 3) != 0 || width == 0 || height == 0 || width > 32767 || height > 32767 || (flags & 1) != 0)
        return NULL;
    image = hd_bitmap_create(width, height);
    if (image == NULL)
        return NULL;
    source = (PSX_RECT){0, 0, (sint16)width, (sint16)height};
    gpu_frame_begin();
    result = bitmap_decode_to(asset, bytes, &source, &source, flags, hd_bitmap_output, image);
    gpu_frame_end();
    if (result < 0)
    {
        hd_bitmap_free(image);
        return NULL;
    }
    vid_tex_commit(image->pixels);
    return image;
}

sint32 hd_bitmap_upload(HD_BITMAP *image, const PSX_RECT *destination)
{
    if (image == NULL || destination == NULL || destination->w != image->width || destination->h != image->height)
        return 0;
    return gpu_load_image_span(destination, image->native, (size_t)image->width * image->height * sizeof(uint16)) == 0;
}

sint32 hd_bitmap_draw(HD_BITMAP *image, const PSX_RECT *destination, float offset_x, float offset_y, float width, float height)
{
    float uniforms[2][4];
    if (image == NULL || destination == NULL || destination->w <= 0 || destination->h <= 0 || !(width > 0 && height > 0) || !isfinite(width) || !isfinite(height) || !isfinite(offset_x) || !isfinite(offset_y))
        return 0;
    uniforms[0][0] = (float)destination->x;
    uniforms[0][1] = (float)destination->y;
    uniforms[0][2] = (float)destination->w;
    uniforms[0][3] = (float)destination->h;
    uniforms[1][0] = offset_x;
    uniforms[1][1] = offset_y;
    uniforms[1][2] = 1 / width;
    uniforms[1][3] = 1 / height;
    vid_uniforms(&uniforms[0][0], 2);
    vid_pass(image->material);
    return vid_submit(image->geometry, NULL, 0, 6);
}

typedef struct HD_UI_BATCH
{
    uint32 first, count, mode, stp;
    sint32 clip[4];
} HD_UI_BATCH;

struct HD_UI
{
    VID_GEOMETRY *geometry;
    VID_SHADER *shader;
    VID_MATERIAL *materials[5][3];
    VID_TEXTURE *vram;
    HD_UI_BATCH *batches;
    uint32 capacity, used, batch_capacity, batch_count;
    sint32 dirty, textured;
    float layout_width;
};

HD_UI *hd_ui_create(void)
{
    HD_UI *ui = calloc(1, sizeof(*ui));
    if (ui == NULL)
    {
        return NULL;
    }
    ui->shader = hd_shaders[HD_SHADER_UI];
    if (ui->shader == NULL)
    {
        free(ui);
        return NULL;
    }
    return ui;
}

static void hd_ui_free_materials(HD_UI *ui)
{
    uint32 mode, stp;
    for (mode = 0; mode < 5; ++mode)
    {
        for (stp = 0; stp < 3; ++stp)
        {
            vid_mat_free(ui->materials[mode][stp]);
            ui->materials[mode][stp] = NULL;
        }
    }
}

void hd_ui_free(HD_UI *ui)
{
    if (ui != NULL)
    {
        hd_ui_free_materials(ui);
        vid_mesh_free(ui->geometry);
        free(ui->batches);
        free(ui);
    }
}

void hd_ui_clear(HD_UI *ui)
{
    ui->used = ui->batch_count = 0;
    ui->textured = 0;
    ui->dirty = 1;
}

static void hd_ui_batch(HD_UI *ui, uint32 first, uint32 count, uint32 mode, uint32 stp, const sint32 clip[4])
{
    HD_UI_BATCH *batch = ui->batch_count != 0 ? &ui->batches[ui->batch_count - 1] : NULL;
    if (batch != NULL && batch->first + batch->count == first && batch->mode == mode && batch->stp == stp && memcmp(batch->clip, clip, sizeof(batch->clip)) == 0)
    {
        batch->count += count;
    }
    else
    {
        batch = &ui->batches[ui->batch_count++];
        *batch = (HD_UI_BATCH){
            first, count, mode, stp, {clip[0], clip[1], clip[2], clip[3]}
        };
    }
}

static sint32 hd_ui_append_at(HD_UI *ui, const GpuDrawPrimitive *primitive, float origin_x, float origin_y)
{
    static const uint32 quad[6] = {0, 1, 2, 1, 3, 2};
    uint32 count, mode, stp, index, vertices_limit = 0xFFFFFFFF / sizeof(VID_VERTEX2D);
    VID_VERTEX2D *vertices;
    GpuDrawVertex points[4];
    float line_x[4] = {0}, line_y[4] = {0};
    if (primitive == NULL || primitive->count < 2 || primitive->count > 4 || primitive->mask != 0 || (ui->geometry != NULL && vid_mesh_data_2d(ui->geometry) == NULL))
    {
        return 0;
    }
    count = primitive->count == 3 ? 3 : 6;
    if (ui->used > vertices_limit - count || ui->batch_count > 0xFFFFFFFF / sizeof(HD_UI_BATCH) - 2)
    {
        return 0;
    }
    if (ui->used + count > ui->capacity)
    {
        uint32 capacity = ui->capacity < 256 ? 256 : ui->capacity <= vertices_limit / 2 ? ui->capacity * 2 : vertices_limit;
        VID_GEOMETRY *geometry = vid_mesh_create_2d(capacity);
        if (geometry == NULL)
        {
            return 0;
        }
        if (ui->used != 0)
            memcpy(vid_mesh_data_2d(geometry), vid_mesh_data_2d(ui->geometry), (size_t)ui->used * sizeof(VID_VERTEX2D));
        vid_mesh_free(ui->geometry);
        ui->geometry = geometry;
        ui->capacity = capacity;
    }
    if (ui->batch_count + 2 > ui->batch_capacity)
    {
        uint32 capacity = ui->batch_capacity < 128 ? 128 : ui->batch_capacity <= 0xFFFFFFFF / sizeof(HD_UI_BATCH) / 2 ? ui->batch_capacity * 2 : 0xFFFFFFFF / sizeof(HD_UI_BATCH);
        HD_UI_BATCH *batches = realloc(ui->batches, (size_t)capacity * sizeof(*batches));
        if (batches == NULL)
        {
            return 0;
        }
        ui->batches = batches;
        ui->batch_capacity = capacity;
    }
    memcpy(points, primitive->vertex, sizeof(points));
    if (primitive->count == 2)
    {
        float dx = (float)points[1].x - points[0].x, dy = (float)points[1].y - points[0].y;
        float length = hypotf(dx, dy), nx = length > 0 ? -dy / length * 0.5f : 0.5f;
        float ny = length > 0 ? dx / length * 0.5f : 0;
        points[2] = points[0];
        points[3] = points[1];
        line_x[0] = line_x[1] = nx + 0.5f;
        line_y[0] = line_y[1] = ny + 0.5f;
        line_x[2] = line_x[3] = -nx + 0.5f;
        line_y[2] = line_y[3] = -ny + 0.5f;
        if (length == 0)
        {
            line_y[1] += 1;
            line_y[3] += 1;
        }
    }
    vertices = vid_mesh_data_2d(ui->geometry) + ui->used;
    for (index = 0; index < count; ++index)
    {
        uint32 lane = count == 3 ? index : quad[index], color = points[lane].rgb;
        VID_VERTEX2D vertex = {0};
        vertex.pos[0] = origin_x + points[lane].x + line_x[lane];
        vertex.pos[1] = origin_y + points[lane].y + line_y[lane];
        vertex.pos[3] = vertex.alpha = 1;
        vertex.uv[0] = (float)points[lane].u;
        vertex.uv[1] = (float)points[lane].v;
        /* observer colors are canonical RGB, unlike packed PSX packet colors */
        vertex.color[0] = color >> 16 & 255;
        vertex.color[1] = color >> 8 & 255;
        vertex.color[2] = color & 255;
        vertex.color[3] = 255;
        vertex.tex[0] = primitive->page;
        vertex.tex[1] = primitive->clut;
        vertex.tex[2] = ((primitive->flags & GPU_DRAW_TEXTURE) != 0 ? HD_TEXTURED : 0) | ((primitive->flags & GPU_DRAW_RAW) != 0 ? HD_RAW_TEXTURE : 0);
        vertex.rect[0] = (uint16)primitive->texture_window;
        vertex.rect[1] = (uint16)(primitive->texture_window >> 16);
        if (ui->layout_width > 0)
        {
            sint32 clip_left = primitive->clip[0], clip_right = primitive->clip[2];
            sint32 anchor = hud_packet_anchor(gpu_draw_observer_source(NULL), gpu_draw_observer_command_word(), clip_right - clip_left < 200);
            float source_anchor = anchor < 0 ? (float)clip_left : anchor > 0 ? (float)clip_right : (clip_left + clip_right) * 0.5f;
            /* a screen-filling color tile spans the expanded viewport */
            if (!(primitive->flags & GPU_DRAW_TEXTURE) && primitive->count == 4 && points[0].x <= clip_left && points[1].x >= clip_right && points[0].y <= primitive->clip[1] && points[2].y >= primitive->clip[3])
                source_anchor = (float)points[lane].x;
            vertex.pos[2] = source_anchor / ui->layout_width - 0.5f;
        }
        vertices[index] = vertex;
    }
    mode = (primitive->flags & GPU_DRAW_BLEND) != 0 ? 1 + ((primitive->page >> 5) & 3) : 0;
    stp = mode != 0 && (primitive->flags & GPU_DRAW_TEXTURE) != 0 ? 2 : 0;
    if (stp != 0)
    {
        hd_ui_batch(ui, ui->used, count, 0, 1, primitive->clip);
    }
    hd_ui_batch(ui, ui->used, count, mode, stp, primitive->clip);
    ui->used += count;
    ui->textured |= (primitive->flags & GPU_DRAW_TEXTURE) != 0;
    ui->dirty = 1;
    return 1;
}

sint32 hd_ui_append(HD_UI *ui, const GpuDrawPrimitive *primitive)
{
    return hd_ui_append_at(ui, primitive, 0, 0);
}

sint32 hd_ui_draw(HD_UI *ui, VID_TEXTURE *vram, float offset_x, float offset_y, float width, float height)
{
    uint32 index;
    if (!(width > 0 && height > 0) || !isfinite(width) || !isfinite(height) || !isfinite(offset_x) || !isfinite(offset_y) || (ui->textured && vram == NULL))
    {
        return 0;
    }
    if (ui->vram != vram)
    {
        hd_ui_free_materials(ui);
        ui->vram = vram;
    }
    if (ui->dirty && ui->geometry != NULL)
    {
        vid_mesh_commit(ui->geometry);
        ui->dirty = 0;
    }
    for (index = 0; index < ui->batch_count; ++index)
    {
        const HD_UI_BATCH *batch = &ui->batches[index];
        VID_MATERIAL **material = &ui->materials[batch->mode][batch->stp];
        float uniforms[3][4] = {
            {offset_x,                                            offset_y,              2 / width,             2 / height           },
            {(float)batch->clip[0],                               (float)batch->clip[1], (float)batch->clip[2], (float)batch->clip[3]},
            {ui->layout_width > 0 ? width - ui->layout_width : 0, 0,                     0,                     0                    },
        };
        if (*material == NULL)
        {
            VID_MATERIAL_DATA *data;
            *material = vid_mat_create();
            if (*material == NULL)
            {
                return 0;
            }
            data = vid_mat_data(*material);
            data->shader = ui->shader;
            data->texture = vram;
            data->blend = batch->mode == 0 ? VID_BLEND_NONE : batch->mode == 1 ? VID_BLEND_ALPHA : batch->mode == 3 ? VID_BLEND_SUBTRACT : VID_BLEND_ADD;
            data->params[0] = (float)batch->stp;
            data->params[1] = batch->mode == 1 ? 0.5f : 0;
            data->params[2] = batch->mode == 4 ? 0.75f : 0;
            vid_mat_commit(*material);
        }
        vid_uniforms(&uniforms[0][0], 3);
        vid_pass(*material);
        if (!vid_submit(ui->geometry, NULL, batch->first, batch->count))
        {
            return 0;
        }
    }
    return 1;
}

enum
{
    HD_GROUND_PHYSICAL,
    HD_GROUND_ORDERED,
    HD_GROUND_DEPTH,
    HD_GROUND_PASSES
};

static const char hd_terrain_vertex_shader[] = "layout(location=0) in vec4 aPos;layout(location=4) in vec4 aExtra;\n"
                                               "uniform highp usampler2D uAux0;uniform highp usampler2D uAux1;uniform "
                                               "highp usampler2D uAux2;\n"
                                               "uniform vec4 uDraw[28];out vec3 vAtmospherePoint;flat out vec4 "
                                               "vGround;flat out vec4 vFarFog;flat out vec3 vFogBase,vFogHorizon;out vec3 "
                                               "vFogDelta;out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;\n"
                                               "flat out uvec4 vTexture;flat out uvec4 vRegion;\n"
                                               "uvec4 hdField(ivec2 p){int "
                                               "key=int(((uint(p.x)>>6)<<7)+((uint(p.y)>>6)<<2))/4+32;\n"
                                               "if(key<0||key>=1088)return uvec4(0u);uvec4 "
                                               "bank=texelFetch(uAux2,ivec2(key%32,key/32),0);\n"
                                               "if(bank.w==0u)return uvec4(0u);int "
                                               "id=int(bank.x)*4096+(p.x&63)*64+(p.y&63);\n"
                                               "return texelFetch(uAux0,ivec2(id%512,id/512),0);}\n"
                                               "uvec4 hdSurface(int material,int corner){int id=material*5+corner;return "
                                               "texelFetch(uAux1,ivec2(id%16,id/16),0);}\n"
                                               "vec3 hdPoint(ivec2 cell,int corner,out float shade){ivec2 "
                                               "p=cell+ivec2(corner&1,corner>>1);uvec4 f=hdField(p);\n"
                                               "float h=mix(float(f.x&2047u),float(f.y&2047u),uDraw[4].z);\n"
                                               "shade=mix(float(f.x>>11),float(f.y>>11),uDraw[4].z)/32.0;\n"
                                               "return vec3(float(p.x)*65536.0,h*2048.0,float(p.y)*65536.0);}\n"
                                               "vec3 hdView(vec3 p){vec4 v=vec4(p,1.0);return "
                                               "vec3(dot(uDraw[0],v),dot(uDraw[1],v),dot(uDraw[2],v));}\n"
                                               "void "
                                               "main(){vAtmospherePoint=vec3(0.0);vFogDelta=vec3(0.0);vFarFog=vec4(uDraw["
                                               "10].xyz,0.0);vFogBase=uDraw[11].xyz;vFogHorizon=uDraw[12].xyz;vGround="
                                               "vec4(uDraw[3].zw,uDraw[6].z,0.0);vUV=vec2(0.0);vColor=vec4(0.0);vDepth=0."
                                               "0;vFog=vec2(0.0);vTexture=uvec4(0u);vRegion=uvec4(0u,0u,1u,1u);\n"
                                               "ivec2 cell=ivec2(uDraw[4].xy)+ivec2(aPos.x,aPos.z);uvec4 "
                                               "f=hdField(cell);int material=int(f.z);\n"
                                               "vFarFog.w=hdSurface(material,0).z==0u?1.0:0.0;\n"
                                               "uvec4 "
                                               "info=hdSurface(material,0);if(f.w==0u||(info.z==0u&&vFarFog.w==0.0)||"
                                               "hdField(cell+ivec2(1,0)).w==0u||\n"
                                               "hdField(cell+ivec2(0,1)).w==0u||hdField(cell+ivec2(1,1)).w==0u){gl_"
                                               "Position=vec4(0.0,0.0,-2.0,1.0);return;}\n"
                                               "int order0[6]=int[6](0,1,2,1,3,2);int order1[6]=int[6](1,3,0,3,2,0);\n"
                                               "int ordinal=int(aExtra.x);bool alternate=(info.w&1u)!=0u;int "
                                               "corner=alternate?order1[ordinal]:order0[ordinal];\n"
                                               "int pageCorner=ordinal<3?(alternate?3:1):(alternate?0:2);\n"
                                               "float shade;vec3 world=hdPoint(cell,corner,shade);vec3 "
                                               "p=hdView(world);vAtmospherePoint=p;\n"
                                               "float nearZ=uDraw[3].z,farZ=uDraw[3].w;\n"
                                               "gl_Position=vec4(p.x*uDraw[3].x,-p.y*uDraw[3].y,p.z*(farZ+nearZ)/"
                                               "(farZ-nearZ)-2.0*farZ*nearZ/(farZ-nearZ),p.z);\n"
                                               "vec3 "
                                               "intensity=uDraw[5].xyz+shade*uDraw[7].xyz;vColor=vec4(clamp(intensity*("
                                               "128.0/255.0),vec3(0.0),vec3(1.0)),1.0);\n"
                                               "uint palette=uint(uDraw[4].w);uvec4 region=hdSurface(material,4);\n"
                                               "vUV=vec2(hdSurface(material,corner).xy)+vec2(0.5)-vec2(region.xy);vRegion="
                                               "region;\n"
                                               "vTexture=uvec4(hdSurface(material,pageCorner).z,palette,1u|((info.w&2u)!="
                                               "0u?2u:0u),uint(material));vDepth=p.z;}\n";

typedef struct HD_TERRAIN_BANK
{
    uint16 previous[4096], current[4096];
    uint8 material[4096];
    uint16 low, high;
    sint32 valid;
} HD_TERRAIN_BANK;

typedef struct HD_TERRAIN
{
    HD_TERRAIN_BANK bank[64];
    const TERRAIN_ZONE *map_owner[1088];
    uint16 map_id[1088];
    TERRAIN_SURFACE surfaces[256];
    uint32 tile_size, mask_active;
    VEC3F ambient, light, fog, horizon;
    uint16 clut;
    VID_TEXTURE *field, *surface, *map, *vram, *shadow;
    VID_TEXTURE *tiles;
    uint16 *tile_words;
    TERRAIN_SURFACE tile_sources[256];
    uint32 tile_width, tile_version;
    uint16 tile_clut;
    sint32 tiles_valid;
    VID_GEOMETRY *geometry;
    VID_SHADER *shader;
    VID_MATERIAL *materials[HD_GROUND_PASSES];
} HD_TERRAIN;

static void hd_terrain_free(HD_TERRAIN *state)
{
    if (state != NULL)
    {
        uint32 pass;
        for (pass = 0; pass < HD_GROUND_PASSES; ++pass)
        {
            vid_mat_free(state->materials[pass]);
        }
        vid_mesh_free(state->geometry);
        vid_tex_free(state->field);
        vid_tex_free(state->surface);
        vid_tex_free(state->map);
        vid_tex_free(state->tiles);
        free(state->tile_words);
        free(state);
    }
}

static uint16 hd_terrain_word(uint32 page, uint32 clut, uint32 u, uint32 v)
{
    uint32 depth = page >> 7 & 3;
    uint32 x = (page & 15) * 64, y = (gpu_texture_page_y(page) + v) & (GPU_VRAM_HEIGHT - 1u);
    if (depth == 2)
        return VRAM[y * GPU_VRAM_WIDTH + ((x + u) & 1023)];
    uint32 bits = depth == 0 ? 4 : 8;
    uint32 word = VRAM[y * GPU_VRAM_WIDTH + ((x + (u >> (depth == 0 ? 2 : 1))) & 1023)];
    uint32 index = word >> ((u & (depth == 0 ? 3 : 1)) * bits) & ((1u << bits) - 1);
    return VRAM[(clut >> 6 & 511) * GPU_VRAM_WIDTH + (((clut & 63) * 16 + index) & 1023)];
}

static sint32 hd_terrain_mips(HD_TERRAIN *state)
{
    uint32 version = gpu_vram_version(), width = state->tile_size != 0 ? state->tile_size : 1;
    if (state->tiles_valid && state->tile_width == width && state->tile_version == version && state->tile_clut == state->clut && memcmp(state->tile_sources, state->surfaces, sizeof(state->surfaces)) == 0)
        return 1;
    if (width > 256)
        return 0;
    if (state->tiles == NULL || state->tile_width != width)
    {
        VID_TEXTURE *tiles = vid_tex_create_array(width, width, 256);
        uint16 *words = calloc((size_t)width * width * 256, sizeof(*words));
        if (tiles == NULL || words == NULL)
        {
            vid_tex_free(tiles);
            free(words);
            return 0;
        }
        /* material references must follow the resized array owner */
        for (uint32 pass = 0; pass < HD_GROUND_PASSES; ++pass)
        {
            vid_mat_free(state->materials[pass]);
            state->materials[pass] = NULL;
        }
        vid_tex_free(state->tiles);
        free(state->tile_words);
        state->tiles = tiles;
        state->tile_words = words;
        state->tile_width = width;
        state->tiles_valid = 0;
    }
    uint8 *pixels = vid_tex_data(state->tiles);
    if (pixels == NULL)
        return 0;
    sint32 changed = !state->tiles_valid;
    for (uint32 layer = 0; layer < 256; ++layer)
    {
        const TERRAIN_SURFACE *surface = &state->surfaces[layer];
        uint32 min_u = 255, min_v = 255, max_u = 0, max_v = 0;
        for (uint32 corner = 0; corner < 4; ++corner)
        {
            uint32 u = surface->corner[corner].uv.u, v = surface->corner[corner].uv.v;
            if (u < min_u)
                min_u = u;
            if (v < min_v)
                min_v = v;
            if (u > max_u)
                max_u = u;
            if (v > max_v)
                max_v = v;
        }
        for (uint32 y = 0; y < width; ++y)
        {
            for (uint32 x = 0; x < width; ++x)
            {
                uint32 u = min_u + (x < max_u - min_u + 1 ? x : max_u - min_u);
                uint32 v = min_v + (y < max_v - min_v + 1 ? y : max_v - min_v);
                uint16 word = surface->corner[0].page != 0 ? hd_terrain_word(surface->corner[0].page, state->clut, u, v) : 0;
                uint32 index = (layer * width + y) * width + x;
                if (state->tiles_valid && state->tile_words[index] == word)
                    continue;
                state->tile_words[index] = word;
                pixels[index * 4] = (uint8)((word & 31) << 3 | (word & 31) >> 2);
                pixels[index * 4 + 1] = (uint8)((word >> 5 & 31) << 3 | (word >> 5 & 31) >> 2);
                pixels[index * 4 + 2] = (uint8)((word >> 10 & 31) << 3 | (word >> 10 & 31) >> 2);
                pixels[index * 4 + 3] = word != 0 ? 255 : 0;
                changed = 1;
            }
        }
    }
    if (changed)
        vid_tex_commit(state->tiles);
    memcpy(state->tile_sources, state->surfaces, sizeof(state->surfaces));
    state->tile_version = version;
    state->tile_clut = state->clut;
    state->tiles_valid = 1;
    return 1;
}

static sint32 hd_terrain_capture(HD_TERRAIN *state, sint32 reset)
{
    TERRAIN_HD_SOURCE source = terrain_hd_source();
    uint32 zone, index;
    uint16 *field = (uint16 *)vid_tex_data(state->field), *mapping = (uint16 *)vid_tex_data(state->map);
    sint32 map_changed = 0;
    if (field == NULL || mapping == NULL)
    {
        return 0;
    }
    for (zone = 0; zone < 64; ++zone)
    {
        const TERRAIN_ZONE *input = source.zones[zone];
        HD_TERRAIN_BANK *bank = &state->bank[zone];
        if (input == NULL)
        {
            if (bank->valid)
            {
                memset(field + zone * 4096 * 4, 0, 4096 * 4 * sizeof(uint16));
                vid_tex_commit_rows(state->field, zone * 8, 8);
                bank->valid = 0;
            }
            continue;
        }
        /* observe every existing height writer without adding gameplay invalidation
     * hooks */
        if (!reset && bank->valid && memcmp(bank->current, input->height_light, sizeof(bank->current)) == 0 && memcmp(bank->material, input->material, sizeof(bank->material)) == 0 && memcmp(bank->previous, bank->current, sizeof(bank->current)) == 0)
        {
            continue;
        }
        if (!bank->valid || reset)
            memcpy(bank->current, input->height_light, sizeof(bank->current));
        memcpy(bank->previous, bank->current, sizeof(bank->previous));
        memcpy(bank->current, input->height_light, sizeof(bank->current));
        memcpy(bank->material, input->material, sizeof(bank->material));
        bank->valid = 1;
        bank->low = 2047;
        bank->high = 0;
        for (index = 0; index < 4096; ++index)
        {
            uint16 *pixel = field + (zone * 4096 + index) * 4;
            uint16 a = bank->previous[index] & 2047, b = bank->current[index] & 2047;
            pixel[0] = bank->previous[index];
            pixel[1] = bank->current[index];
            pixel[2] = bank->material[index];
            pixel[3] = 1;
            if (a < bank->low)
                bank->low = a;
            if (b < bank->low)
                bank->low = b;
            if (a > bank->high)
                bank->high = a;
            if (b > bank->high)
                bank->high = b;
        }
        vid_tex_commit_rows(state->field, zone * 8, 8);
    }
    for (index = 0; index < 1088; ++index)
    {
        const TERRAIN_ZONE *owner = source.map[index];
        if (!reset && state->map_owner[index] == owner)
            continue;
        state->map_owner[index] = owner;
        state->map_id[index] = 0xFFFF;
        for (zone = 0; owner != NULL && zone < 64; ++zone)
        {
            if (source.zones[zone] == owner)
            {
                state->map_id[index] = (uint16)zone;
                break;
            }
        }
        if (owner != NULL && state->map_id[index] == 0xFFFF)
            return 0;
        mapping[index * 4] = state->map_id[index] == 0xFFFF ? 0 : state->map_id[index];
        mapping[index * 4 + 3] = owner != NULL;
        map_changed = 1;
    }
    if (map_changed)
        vid_tex_commit(state->map);
    if (reset || state->tile_size != source.tile_size || memcmp(state->surfaces, source.surfaces, sizeof(state->surfaces)) != 0)
    {
        uint16 *pixels = (uint16 *)vid_tex_data(state->surface);
        if (pixels == NULL)
            return 0;
        memcpy(state->surfaces, source.surfaces, sizeof(state->surfaces));
        state->tile_size = source.tile_size;
        for (index = 0; index < 256; ++index)
        {
            const TERRAIN_SURFACE *material = &source.surfaces[index];
            uint32 corner, min_u = 255, max_u = 0, min_v = 255, max_v = 0, same_page = 1;
            uint16 *out = pixels + index * 20;
            for (corner = 0; corner < 4; ++corner)
            {
                uint32 u = material->corner[corner].uv.u, v = material->corner[corner].uv.v;
                if (u < min_u)
                    min_u = u;
                if (u > max_u)
                    max_u = u;
                if (v < min_v)
                    min_v = v;
                if (v > max_v)
                    max_v = v;
                if (material->corner[corner].page != material->corner[0].page)
                    same_page = 0;
                out[corner * 4] = (uint16)u;
                out[corner * 4 + 1] = (uint16)v;
                out[corner * 4 + 2] = material->corner[corner].page;
                out[corner * 4 + 3] = material->alternate != 0;
            }
            out[16] = (uint16)min_u;
            out[17] = (uint16)min_v;
            out[18] = (uint16)(max_u - min_u + 1);
            out[19] = (uint16)(max_v - min_v + 1);
            if (same_page && out[18] > 1 && out[19] > 1 && out[18] <= source.tile_size && out[19] <= source.tile_size)
                out[3] |= 2;
        }
        vid_tex_commit(state->surface);
    }
    state->ambient = (VEC3F){level_colors.ambient.r / 256.0f, level_colors.ambient.g / 256.0f, level_colors.ambient.b / 256.0f};
    state->light = (VEC3F){level_color_matrix.m[0][0] / 4096.0f, level_color_matrix.m[1][0] / 4096.0f, level_color_matrix.m[2][0] / 4096.0f};
    state->fog = (VEC3F){level_colors.fog.r / 255.0f, level_colors.fog.g / 255.0f, level_colors.fog.b / 255.0f};
    state->horizon = (VEC3F){level_colors.horizon[1].r / 255.0f, level_colors.horizon[1].g / 255.0f, level_colors.horizon[1].b / 255.0f};
    state->clut = terrain_render.fog_clut;
    return 1;
}

static HD_TERRAIN *hd_terrain_create(VID_SHADER *shader)
{
    HD_TERRAIN *state = calloc(1, sizeof(*state));
    VID_VERTEX16 *vertices;
    uint32 x, z, corner, index = 0;
    if (state == NULL)
        return NULL;
    state->shader = shader;
    state->field = vid_tex_create_fmt(512, 512, VID_RGBA16UI);
    state->surface = vid_tex_create_fmt(16, 80, VID_RGBA16UI);
    state->map = vid_tex_create_fmt(32, 34, VID_RGBA16UI);
    state->geometry = vid_mesh_create_16(16 * 16 * 6);
    if (state->field == NULL || state->surface == NULL || state->map == NULL || state->geometry == NULL)
    {
        hd_terrain_free(state);
        return NULL;
    }
    vertices = vid_mesh_data_16(state->geometry);
    for (x = 0; x < 16; ++x)
    {
        for (z = 0; z < 16; ++z)
        {
            for (corner = 0; corner < 6; ++corner)
            {
                VID_VERTEX16 vertex = {0};
                vertex.pos[0] = (sint16)x;
                vertex.pos[2] = (sint16)z;
                vertex.extra[0] = (float)corner;
                vertices[index++] = vertex;
            }
        }
    }
    vid_mesh_commit(state->geometry);
    vid_mesh_static(state->geometry);
    if (!hd_terrain_capture(state, 1))
    {
        hd_terrain_free(state);
        return NULL;
    }
    return state;
}

static sint32 hd_terrain_map_id(const HD_TERRAIN *state, sint32 x, sint32 z)
{
    /* keep the source unsigned shifts before signed flat-map division */
    sint32 key = (sint32)((((uint32)x >> 6) << 7) + (((uint32)z >> 6) << 2)) / 4 + 32;
    return key >= 0 && key < 1088 && state->map_id[key] != 0xFFFF ? state->map_id[key] : -1;
}

typedef struct HD_VIEW_BOUNDS
{
    float min_x, max_x, min_z, max_z;
} HD_VIEW_BOUNDS;

static float hd_camera_radius_scale(const MATRIXF *camera)
{
    float bound = 0;
    for (uint32 column = 0; column < 3; ++column)
    {
        float sum = 0;
        for (uint32 other = 0; other < 3; ++other)
        {
            float product = 0;
            for (uint32 row = 0; row < 3; ++row)
            {
                product += camera->m[row][column] * camera->m[row][other];
            }
            sum += fabsf(product);
        }
        bound = fmaxf(bound, sum);
    }
    /* the Gram matrix row norm bounds the largest squared stretch */
    return sqrtf(bound);
}

static HD_VIEW_BOUNDS hd_view_bounds(const MATRIXF *camera, const HD_MODEL_DRAW *draw)
{
    HD_VIEW_BOUNDS bounds = {FLT_MAX, -FLT_MAX, FLT_MAX, -FLT_MAX};
    XASSERT(draw->focal_x > 0 && draw->focal_y > 0 && draw->near_z > 0 && draw->far_z > draw->near_z);
    /* fixed-point camera bases retain scale and shear, so transpose is not an
   * inverse */
    double a = camera->m[0][0], b = camera->m[0][1], c = camera->m[0][2];
    double d = camera->m[1][0], e = camera->m[1][1], f = camera->m[1][2];
    double g = camera->m[2][0], h = camera->m[2][1], i = camera->m[2][2];
    double determinant = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    XASSERT(isfinite(determinant) && fabs(determinant) >= 0.000001);
    for (uint32 corner = 0; corner < 8; ++corner)
    {
        double z = (corner & 4) != 0 ? draw->far_z : draw->near_z;
        double x = ((corner & 1) != 0 ? z : -z) / draw->focal_x - camera->t[0];
        double y = ((corner & 2) != 0 ? z : -z) / draw->focal_y - camera->t[1];
        z -= camera->t[2];
        float world_x = (float)(((e * i - f * h) * x + (c * h - b * i) * y + (b * f - c * e) * z) / determinant);
        float world_z = (float)(((d * h - e * g) * x + (b * g - a * h) * y + (a * e - b * d) * z) / determinant);
        bounds.min_x = fminf(bounds.min_x, world_x);
        bounds.max_x = fmaxf(bounds.max_x, world_x);
        bounds.min_z = fminf(bounds.min_z, world_z);
        bounds.max_z = fmaxf(bounds.max_z, world_z);
    }
    /* conservative padding protects chunk boundaries from float dot-product
   * rounding */
    bounds.min_x -= 65536;
    bounds.min_z -= 65536;
    bounds.max_x += 65536;
    bounds.max_z += 65536;
    return bounds;
}

static sint32 hd_terrain_draw(HD_TERRAIN *state, VID_TEXTURE *vram, const MATRIXF *camera, const HD_MODEL_DRAW *draw, uint32 pass, const HD_VIEW_BOUNDS *view)
{
    HD_VIEW_BOUNDS visible = view != NULL ? *view : hd_view_bounds(camera, draw);
    float clip_scale = hd_camera_radius_scale(camera);
    sint32 x, z;
    sint32 minimum_x = (sint32)floorf(visible.min_x / (16 * 65536.0f));
    sint32 maximum_x = (sint32)floorf(visible.max_x / (16 * 65536.0f));
    sint32 minimum_z = (sint32)floorf(visible.min_z / (16 * 65536.0f));
    sint32 maximum_z = (sint32)floorf(visible.max_z / (16 * 65536.0f));
    float uniforms[27][4] = {
        {0},
    };
    uint32 row, column;
    if (!hd_terrain_mips(state))
        return 0;
    VID_MATERIAL **material = &state->materials[pass];
    uint32 masked = vid_mask_available() != 0;
    VID_TEXTURE *shadow = draw->shadows && hd_shadows.ready ? vid_target_texture(hd_shadows.depth) : NULL;
    if (state->vram != vram || state->mask_active != masked || state->shadow != shadow || *material == NULL)
    {
        VID_MATERIAL_DATA *data;
        if (state->vram != vram || state->mask_active != masked || state->shadow != shadow)
        {
            for (row = 0; row < HD_GROUND_PASSES; ++row)
            {
                vid_mat_free(state->materials[row]);
                state->materials[row] = NULL;
            }
        }
        *material = vid_mat_create();
        if (*material == NULL)
            return 0;
        state->vram = vram;
        state->mask_active = masked;
        state->shadow = shadow;
        data = vid_mat_data(*material);
        data->shader = state->shader;
        data->texture = vram;
        data->aux[0] = state->field;
        data->aux[1] = state->surface;
        data->aux[2] = state->map;
        data->aux[5] = state->tiles;
        data->aux_filter[5] = VID_FILTER_ANISOTROPIC;
        data->aux[3] = shadow;
        data->aux[4] = shadow != NULL ? hd_shadows.records : NULL;
        data->depth_test = data->depth_write = 1;
        data->cull = 2;
        data->mask = masked && pass != HD_GROUND_DEPTH ? VID_MASK_WRITE_CLEAR : 0;
        data->surface_write = masked && pass != HD_GROUND_DEPTH ? VID_SURFACE_WITH_COLOR : VID_SURFACE_NONE;
        if (pass == HD_GROUND_DEPTH)
        {
            data->blend = VID_BLEND_ALPHA;
            data->params[1] = 1;
        }
        vid_mat_commit(*material);
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            uniforms[row][column] = camera->m[row][column];
        }
        uniforms[row][3] = camera->t[row];
    }
    uniforms[3][0] = draw->focal_x;
    uniforms[3][1] = draw->focal_y;
    uniforms[3][2] = draw->near_z;
    uniforms[3][3] = draw->far_z;
    uniforms[4][2] = draw->fraction;
    uniforms[4][3] = (float)state->clut;
    uniforms[5][0] = state->ambient.x;
    uniforms[5][1] = state->ambient.y;
    uniforms[5][2] = state->ambient.z;
    uniforms[6][2] = pass == HD_GROUND_ORDERED ? 64 * 8 * 256 : 0;
    uniforms[7][0] = state->light.x;
    uniforms[7][1] = state->light.y;
    uniforms[7][2] = state->light.z;
    uniforms[11][0] = state->fog.x;
    uniforms[11][1] = state->fog.y;
    uniforms[11][2] = state->fog.z;
    vid_pass(*material);
    for (x = minimum_x; x <= maximum_x; ++x)
    {
        for (z = minimum_z; z <= maximum_z; ++z)
        {
            sint32 a, b;
            uint32 low = 2047, high = 0, valid = 0;
            VECTORF center, transformed;
            float bound;
            for (a = 0; a < 2; ++a)
            {
                for (b = 0; b < 2; ++b)
                {
                    sint32 bank = hd_terrain_map_id(state, x * 16 + a * 16, z * 16 + b * 16);
                    if (bank >= 0 && state->bank[bank].valid)
                    {
                        if (state->bank[bank].low < low)
                            low = state->bank[bank].low;
                        if (state->bank[bank].high > high)
                            high = state->bank[bank].high;
                        valid = 1;
                    }
                }
            }
            if (!valid)
                continue;
            center = (VECTORF){(x * 16 + 8) * 65536.0f, (low + high) * 1024.0f, (z * 16 + 8) * 65536.0f};
            RotTransf(camera, &center, &transformed);
            bound = sqrtf(2 * (8 * 65536.0f) * (8 * 65536.0f) + ((high - low) * 1024.0f) * ((high - low) * 1024.0f));
            bound *= clip_scale;
            if (transformed.vz + bound < draw->near_z || transformed.vz - bound > draw->far_z || fabsf(transformed.vx) * draw->focal_x - transformed.vz > bound * sqrtf(1 + draw->focal_x * draw->focal_x) || fabsf(transformed.vy) * draw->focal_y - transformed.vz > bound * sqrtf(1 + draw->focal_y * draw->focal_y))
                continue;
            uniforms[4][0] = (float)(x * 16);
            uniforms[4][1] = (float)(z * 16);
            hd_atmosphere_uniforms(uniforms, draw);
            hd_shadow_uniforms(uniforms, draw);
            vid_uniforms(&uniforms[0][0], 27);
            if (!vid_submit(state->geometry, NULL, 0, 16 * 16 * 6))
                return 0;
        }
    }
    return 1;
}

/* road rows: camera3, projection, phase and source palette cue */
static const char hd_road_vertex_shader[] = "layout(location=1) in vec2 aUV;layout(location=4) in vec4 aExtra;\n"
                                            "layout(location=5) in uvec4 aTexture;layout(location=6) in uvec2 "
                                            "aRegion;\n"
                                            "uniform sampler2D uAux0;uniform vec4 uDraw[28];out vec3 "
                                            "vAtmospherePoint;\n"
                                            "flat out vec4 vGround;flat out vec4 vFarFog;flat out vec3 "
                                            "vFogBase,vFogHorizon;out vec3 vFogDelta;\n"
                                            "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;\n"
                                            "flat out uvec4 vTexture;flat out uvec4 vRegion;\n"
                                            "vec4 hdSample(float id){ivec2 size=textureSize(uAux0,0);ivec2 "
                                            "p=ivec2(int(id)%size.x,int(id)/size.x);\n"
                                            "return "
                                            "mix(texelFetch(uAux0,p,0),texelFetch(uAux0,p+ivec2(0,size.y/"
                                            "2),0),clamp(uDraw[4].x,0.0,1.0));}\n"
                                            "void "
                                            "main(){vAtmospherePoint=vec3(0.0);vFogDelta=vec3(0.0);vFarFog=vec4(0.0);"
                                            "vFogBase=vFogHorizon=vec3(0.0);vGround=vec4(uDraw[3].zw,uDraw[5].x,uDraw["
                                            "5].y);vec4 source=vec4(hdSample(aExtra.z).xyz,1.0);\n"
                                            "vec3 "
                                            "p=vec3(dot(uDraw[0],source),dot(uDraw[1],source),dot(uDraw[2],source));"
                                            "vAtmospherePoint=p;\n"
                                            "float nearZ=uDraw[3].z,farZ=uDraw[3].w;\n"
                                            "gl_Position=vec4(p.x*uDraw[3].x,-p.y*uDraw[3].y,p.z*(farZ+nearZ)/"
                                            "(farZ-nearZ)-2.0*farZ*nearZ/(farZ-nearZ),p.z);\n"
                                            "vTexture=aTexture;\n"
                                            "vRegion=uvec4(aTexture.w&255u,aTexture.w>>8,aRegion);vUV=aUV*0.5;\n"
                                            "vColor=vec4(vec3(hdSample(aExtra.w).w/"
                                            "255.0),1.0);vDepth=p.z;vFog=vec2(0.0);}\n";

typedef struct HD_ROAD_PART
{
    const ROAD_STRIP *source;
    uint32 sample, first, count, mode;
    VEC3F low, high;
} HD_ROAD_PART;

typedef struct HD_ROAD_RUN
{
    uint32 first, count, mode, stp;
} HD_ROAD_RUN;

typedef struct HD_ROAD_VIEW
{
    VID_INDEX *indices;
    HD_ROAD_RUN *runs;
    uint32 count, run_count;
} HD_ROAD_VIEW;

typedef struct HD_ROADS
{
    HD_ROAD_PART *parts;
    uint32 part_count, sample_count, vertex_count, width, rows, mask_active;
    uint32 *selection;
    VID_GEOMETRY *geometry;
    VID_TEXTURE *motion, *vram, *shadow;
    VID_SHADER *shader;
    VID_MATERIAL *materials[HD_GROUND_PASSES][5][3];
    HD_ROAD_VIEW view[2];
} HD_ROADS;

static void hd_roads_free(HD_ROADS *state)
{
    uint32 pass, mode, stp, view;
    if (state == NULL)
        return;
    for (pass = 0; pass < HD_GROUND_PASSES; ++pass)
    {
        for (mode = 0; mode < 5; ++mode)
        {
            for (stp = 0; stp < 3; ++stp)
            {
                vid_mat_free(state->materials[pass][mode][stp]);
            }
        }
    }
    for (view = 0; view < 2; ++view)
    {
        vid_index_free(state->view[view].indices);
        free(state->view[view].runs);
    }
    vid_mesh_free(state->geometry);
    vid_tex_free(state->motion);
    free(state->selection);
    free(state->parts);
    free(state);
}

static sint32 hd_roads_capture(HD_ROADS *state, sint32 reset)
{
    float *image;
    uint32 part, lane, axis, offset;
    sint32 dirty = 0;
    if (state->sample_count == 0)
        return 1;
    image = (float *)vid_tex_data(state->motion);
    offset = state->rows * state->width * 4;
    for (part = 0; part < state->part_count; ++part)
    {
        HD_ROAD_PART *range = &state->parts[part];
        const ROAD_STRIP *strip = range->source;
        for (lane = 0; lane < 2 * (strip->seg_count + 1); ++lane)
        {
            float next[4] = {(float)strip->pos.x + strip->v[lane].pos.x * 256.0f, (float)strip->pos.y + strip->v[lane].pos.y * 256.0f, (float)strip->pos.z + strip->v[lane].pos.z * 256.0f, (float)(uint8)strip->v[lane].shade};
            float *previous = image + (range->sample + lane) * 4, *current = previous + offset;
            float old[4];
            memcpy(old, reset ? next : current, sizeof(old));
            dirty |= memcmp(previous, old, sizeof(old)) != 0 || memcmp(current, next, sizeof(next)) != 0;
            memcpy(previous, old, sizeof(old));
            memcpy(current, next, sizeof(next));
            for (axis = 0; axis < 3; ++axis)
            {
                float low = fminf(old[axis], next[axis]), high = fmaxf(old[axis], next[axis]);
                if (lane == 0 || low < range->low.v[axis])
                    range->low.v[axis] = low;
                if (lane == 0 || high > range->high.v[axis])
                    range->high.v[axis] = high;
            }
        }
    }
    if (dirty || reset)
        vid_tex_commit(state->motion);
    return 1;
}

static HD_ROADS *hd_roads_create(VID_SHADER *shader)
{
    const ROAD_STRIP *strip;
    HD_ROADS *state = calloc(1, sizeof(*state));
    uint32 part = 0, sample = 0, first = 0, view, width;
    VID_VERTEX16 *vertices;
    if (state == NULL)
        return NULL;
    state->shader = shader;
    for (strip = road_surface.head; strip != NULL; strip = strip->next)
    {
        /* float sample IDs remain exact and all aggregate counts remain bounded */
        if (strip->seg_count > 8388607 || state->sample_count > 16777216 - 2 * (strip->seg_count + 1))
            goto fail;
        ++state->part_count;
        state->sample_count += 2 * (strip->seg_count + 1);
        state->vertex_count += strip->seg_count * 6;
    }
    if (state->part_count == 0)
        return state;
    state->parts = calloc(state->part_count, sizeof(*state->parts));
    state->selection = calloc(state->vertex_count != 0 ? state->vertex_count : 1, sizeof(*state->selection));
    width = state->sample_count < 256 ? state->sample_count : 256;
    state->width = width;
    state->rows = (state->sample_count + width - 1) / width;
    state->motion = vid_tex_create_fmt(width, state->rows * 2, VID_RGBA32F);
    state->geometry = vid_mesh_create_16(state->vertex_count != 0 ? state->vertex_count : 1);
    if (state->parts == NULL || state->selection == NULL || state->motion == NULL || state->geometry == NULL)
        goto fail;
    for (view = 0; view < 2; ++view)
    {
        state->view[view].indices = vid_index_create(state->vertex_count != 0 ? state->vertex_count : 1);
        state->view[view].runs = calloc(state->vertex_count / 3 + 1, sizeof(HD_ROAD_RUN));
        if (state->view[view].indices == NULL || state->view[view].runs == NULL)
            goto fail;
    }
    vertices = vid_mesh_data_16(state->geometry);
    for (strip = road_surface.head; strip != NULL; strip = strip->next, ++part)
    {
        const TEXTURE *texture = &strip->material->tex;
        uint32 segment, lane;
        uint32 image_width = ((texture->width - 1) & 255) + 1;
        uint32 image_height = ((texture->height - 1) & 255) + 1;
        static const uint32 quad[6] = {0, 1, 2, 1, 3, 2};
        state->parts[part] = (HD_ROAD_PART){strip, sample, first, strip->seg_count * 6, strip->material->flags & 256 ? 1 + ((texture->page >> 5) & 3) : 0};
        for (segment = 0; segment < strip->seg_count; ++segment)
        {
            for (lane = 0; lane < 6; ++lane)
            {
                uint32 corner = quad[lane];
                VID_VERTEX16 vertex = {0};
                vertex.extra[1] = (float)(sample + segment * 2 + 3);
                vertex.extra[2] = (float)(sample + segment * 2 + corner);
                vertex.extra[3] = (float)(sample + segment * 2 + ((strip->material->flags & 2) != 0 ? corner : 0));
                vertex.uv[0] = (sint16)(2 * ((corner & 1) != 0 ? image_width - 1 : 0) + 1);
                vertex.uv[1] = (sint16)(2 * (corner < 2 ? image_height - 1 : 0) + 1);
                vertex.tex[0] = texture->page;
                vertex.tex[1] = texture->clut;
                vertex.tex[2] = HD_TEXTURED | (texture->uv.u + image_width <= 256 && texture->uv.v + image_height <= 256 ? HD_FILTERED : 0);
                vertex.tex[3] = texture->uv.uv;
                vertex.rect[0] = (uint16)image_width;
                vertex.rect[1] = (uint16)image_height;
                vertices[first++] = vertex;
            }
        }
        sample += 2 * (strip->seg_count + 1);
    }
    vid_mesh_commit(state->geometry);
    vid_mesh_static(state->geometry);
    if (!hd_roads_capture(state, 1))
        goto fail;
    return state;
fail:
    hd_roads_free(state);
    return NULL;
}

static void hd_roads_run(HD_ROAD_VIEW *view, uint32 first, uint32 count, uint32 mode, uint32 stp)
{
    HD_ROAD_RUN *last = view->run_count != 0 ? &view->runs[view->run_count - 1] : NULL;
    if (last != NULL && last->mode == mode && last->stp == stp && last->first + last->count == first)
        last->count += count;
    else
        view->runs[view->run_count++] = (HD_ROAD_RUN){first, count, mode, stp};
}

static sint32 hd_sphere_visible(const VECTORF *point, float radius, const HD_MODEL_DRAW *draw)
{
    float left = 1 + draw->center_x, right = 1 - draw->center_x;
    float bottom = 1 + draw->center_y, top = 1 - draw->center_y;
    float x = point->vx * draw->focal_x, y = point->vy * draw->focal_y;
    return point->vz + radius >= draw->near_z && point->vz - radius <= draw->far_z && x - right * point->vz <= radius * sqrtf(right * right + draw->focal_x * draw->focal_x) && -x - left * point->vz <= radius * sqrtf(left * left + draw->focal_x * draw->focal_x) && -y - top * point->vz <= radius * sqrtf(top * top + draw->focal_y * draw->focal_y) && y - bottom * point->vz <= radius * sqrtf(bottom * bottom + draw->focal_y * draw->focal_y);
}

static sint32 hd_roads_draw(HD_ROADS *state, VID_TEXTURE *vram, const MATRIXF *camera, const HD_MODEL_DRAW *draw, uint32 view_index, uint32 pass)
{
    HD_ROAD_VIEW *view = &state->view[view_index];
    float clip_scale = hd_camera_radius_scale(camera);
    uint32 part, count = 0, row, column, index;
    uint32 masked = vid_mask_available() != 0;
    VID_TEXTURE *shadow = draw->shadows && hd_shadows.ready ? vid_target_texture(hd_shadows.depth) : NULL;
    float uniforms[27][4] = {
        {0},
    };
    if (state->vertex_count == 0)
        return 1;
    if (state->vram != vram || state->mask_active != masked || state->shadow != shadow)
    {
        uint32 layer;
        for (layer = 0; layer < HD_GROUND_PASSES; ++layer)
        {
            for (row = 0; row < 5; ++row)
            {
                for (column = 0; column < 3; ++column)
                {
                    vid_mat_free(state->materials[layer][row][column]);
                    state->materials[layer][row][column] = NULL;
                }
            }
        }
        state->vram = vram;
        state->mask_active = masked;
        state->shadow = shadow;
    }
    if (pass != HD_GROUND_DEPTH)
    {
        view->run_count = 0;
        for (part = 0; part < state->part_count; ++part)
        {
            const HD_ROAD_PART *range = &state->parts[part];
            VECTORF center = {(range->low.x + range->high.x) * 0.5f, (range->low.y + range->high.y) * 0.5f, (range->low.z + range->high.z) * 0.5f}, transformed;
            float radius = sqrtf((range->high.x - center.vx) * (range->high.x - center.vx) + (range->high.y - center.vy) * (range->high.y - center.vy) + (range->high.z - center.vz) * (range->high.z - center.vz));
            RotTransf(camera, &center, &transformed);
            if (!hd_sphere_visible(&transformed, radius * clip_scale, draw))
                continue;
            center = (VECTORF){(float)range->source->pos.x, (float)range->source->pos.y, (float)range->source->pos.z};
            RotTransf(camera, &center, &transformed);
            for (index = 0; index < range->count; ++index)
            {
                state->selection[count + index] = range->first + index;
            }
            if (range->mode == 0)
                hd_roads_run(view, count, range->count, 0, 0);
            else
            {
                for (index = 0; index < range->count; index += 6)
                {
                    hd_roads_run(view, count + index, 6, 0, 1);
                    hd_roads_run(view, count + index, 6, range->mode, 2);
                }
            }
            count += range->count;
        }
        if (count != view->count || memcmp(vid_index_data(view->indices), state->selection, count * sizeof(uint32)) != 0)
        {
            memcpy(vid_index_data(view->indices), state->selection, count * sizeof(uint32));
            vid_index_commit(view->indices, count);
            view->count = count;
        }
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            uniforms[row][column] = camera->m[row][column];
        }
        uniforms[row][3] = camera->t[row];
    }
    uniforms[3][0] = draw->focal_x;
    uniforms[3][1] = draw->focal_y;
    uniforms[3][2] = draw->near_z;
    uniforms[3][3] = draw->far_z;
    uniforms[4][0] = draw->fraction;
    uniforms[5][0] = pass == HD_GROUND_ORDERED ? 16 * 8 * 256 : 0;
    uniforms[5][1] = 8;
    hd_atmosphere_uniforms(uniforms, draw);
    hd_shadow_uniforms(uniforms, draw);
    vid_uniforms(&uniforms[0][0], 27);
    for (index = 0; index < view->run_count; ++index)
    {
        const HD_ROAD_RUN *run = &view->runs[index];
        VID_MATERIAL **material = &state->materials[pass][run->mode][run->stp];
        if (pass == HD_GROUND_DEPTH && run->mode != 0)
            continue;
        if (*material == NULL)
        {
            VID_MATERIAL_DATA *data;
            *material = vid_mat_create();
            if (*material == NULL)
                return 0;
            data = vid_mat_data(*material);
            data->shader = state->shader;
            data->texture = vram;
            data->aux[0] = state->motion;
            data->aux[3] = shadow;
            data->aux[4] = shadow != NULL ? hd_shadows.records : NULL;
            data->depth_test = 1;
            data->depth_write = run->mode == 0;
            data->cull = 2;
            data->blend = run->mode == 0 ? VID_BLEND_NONE : run->mode == 1 ? VID_BLEND_ALPHA : run->mode == 3 ? VID_BLEND_SUBTRACT : VID_BLEND_ADD;
            data->params[0] = (float)run->stp;
            data->params[1] = run->mode == 1 ? 0.5f : 0;
            data->params[2] = run->mode == 4 ? 0.75f : 0;
            data->params[3] = data->blend == VID_BLEND_ADD ? 1 : data->blend == VID_BLEND_SUBTRACT ? 2 : 0;
            data->mask = masked && pass != HD_GROUND_DEPTH ? run->stp == 2 ? VID_MASK_WRITE_SET : VID_MASK_WRITE_CLEAR : 0;
            data->surface_write = masked && pass != HD_GROUND_DEPTH && run->mode == 0 ? VID_SURFACE_WITH_COLOR : VID_SURFACE_NONE;
            if (pass == HD_GROUND_DEPTH)
            {
                data->blend = VID_BLEND_ALPHA;
                data->params[1] = 1;
            }
            vid_mat_commit(*material);
        }
        vid_pass(*material);
        if (!vid_submit(state->geometry, view->indices, run->first, run->count))
            return 0;
    }
    return 1;
}

static sint32 hd_ground_draw(HD_TERRAIN *terrain, HD_ROADS *roads, VID_TEXTURE *vram, const MATRIXF *camera, const HD_MODEL_DRAW *draw, uint32 view, const HD_VIEW_BOUNDS *bounds)
{
    /* compose ground priorities, then restore physical occlusion for scene
   * objects */
    return hd_terrain_draw(terrain, vram, camera, draw, HD_GROUND_ORDERED, bounds) && hd_roads_draw(roads, vram, camera, draw, view, HD_GROUND_ORDERED) && vid_clear_depth() && hd_terrain_draw(terrain, vram, camera, draw, HD_GROUND_DEPTH, bounds) && hd_roads_draw(roads, vram, camera, draw, view, HD_GROUND_DEPTH);
}

typedef struct HD_CABLE_SUPPORT
{
    OBJECT *object;
    const OBJECT_TEMPLATE *anchor[2];
    sint32 flipped;
} HD_CABLE_SUPPORT;

typedef struct HD_CABLES
{
    const OBJECT_LIST *source;
    HD_CABLE_SUPPORT *supports;
    uint32 count, width, rows, vertices, output_mask;
    VID_TEXTURE *motion;
    VID_GEOMETRY *geometry;
    VID_MATERIAL *material;
} HD_CABLES;

static sint32 hd_cable_flipped(const OBJECT *object)
{
    sint32 angle = object->rot.y;
    return (angle < 0 ? -angle : angle) > 1024;
}

static void hd_cables_free(HD_CABLES *state)
{
    if (state == NULL)
        return;
    vid_mat_free(state->material);
    vid_mesh_free(state->geometry);
    vid_tex_free(state->motion);
    free(state->supports);
    free(state);
}

static sint32 hd_cables_capture(HD_CABLES *state, sint32 reset)
{
    uint32 support, side, offset = state->width * state->rows * 4;
    float *image;
    sint32 dirty = 0;
    if (state->motion == NULL)
        return 1;
    image = (float *)vid_tex_data(state->motion);
    for (support = 0; support < state->count; ++support)
    {
        const HD_CABLE_SUPPORT *source = &state->supports[support];
        MATRIXF matrix = hd_matrix_float(&source->object->matrix);
        for (side = 0; side < 2; ++side)
        {
            const VECTOR3 *anchor = &source->anchor[side]->pos;
            VECTORF local = {(sint16)(anchor->x >> 8) * 256.0f, (sint16)(anchor->y >> 8) * 256.0f, (sint16)(anchor->z >> 8) * 256.0f}, world;
            float next[4], old[4];
            float *previous = image + (support * 2 + side) * 4, *current = previous + offset;
            RotTransf(&matrix, &local, &world);
            next[0] = world.vx;
            next[1] = world.vy;
            next[2] = world.vz;
            next[3] = 0;
            memcpy(old, reset ? next : current, sizeof(old));
            dirty |= memcmp(previous, old, sizeof(old)) != 0 || memcmp(current, next, sizeof(next)) != 0;
            memcpy(previous, old, sizeof(old));
            memcpy(current, next, sizeof(next));
        }
    }
    if (dirty || reset)
        vid_tex_commit(state->motion);
    return 1;
}

static HD_CABLES *hd_cables_create(const OBJECT_LIST *source)
{
    HD_CABLES *state = calloc(1, sizeof(*state));
    const OBJECT_NODE *node;
    uint32 support = 0, side, lane, first = 0;
    VID_VERTEX16 *vertices;
    static const uint32 quad[6] = {0, 1, 2, 1, 3, 2};
    if (state == NULL)
        return NULL;
    state->source = source;
    if (source == NULL)
        return state;
    for (node = source->head.next; node != &source->tail; node = node->next)
    {
        if (++state->count > 8388608)
            goto fail;
    }
    if (state->count == 0)
        return state;
    state->supports = calloc(state->count, sizeof(*state->supports));
    if (state->supports == NULL)
        goto fail;
    for (node = source->head.next; node != &source->tail; node = node->next, ++support)
    {
        HD_CABLE_SUPPORT *binding = &state->supports[support];
        binding->object = node->object;
        binding->flipped = hd_cable_flipped(node->object);
        for (side = 0; side < 2; ++side)
        {
            binding->anchor[side] = object_find_template(node->object, 0xFFFF8000 | (side ^ binding->flipped));
            if (binding->anchor[side] == NULL)
                goto fail;
        }
    }
    if (state->count < 2)
        return state;
    state->width = state->count * 2 < 256 ? state->count * 2 : 256;
    state->rows = (state->count * 2 + state->width - 1) / state->width;
    state->vertices = (state->count - 1) * 12;
    state->motion = vid_tex_create_fmt(state->width, state->rows * 2, VID_RGBA32F);
    state->geometry = vid_mesh_create_16(state->vertices);
    if (state->motion == NULL || state->geometry == NULL)
        goto fail;
    vertices = vid_mesh_data_16(state->geometry);
    for (support = 0; support + 1 < state->count; ++support)
    {
        for (side = 0; side < 2; ++side)
        {
            for (lane = 0; lane < 6; ++lane)
            {
                VID_VERTEX16 vertex = {0};
                vertex.n[3] = 2;
                vertex.extra[1] = (float)quad[lane];
                vertex.extra[2] = (float)(support * 2 + side);
                vertex.extra[3] = (float)((support + 1) * 2 + side);
                vertex.color[3] = 255;
                vertices[first++] = vertex;
            }
        }
    }
    vid_mesh_commit(state->geometry);
    vid_mesh_static(state->geometry);
    if (!hd_cables_capture(state, 1))
        goto fail;
    return state;
fail:
    hd_cables_free(state);
    return NULL;
}

static sint32 hd_cables_match(const HD_CABLES *state, const OBJECT_LIST *source)
{
    const OBJECT_NODE *node;
    uint32 count = 0;
    if (state == NULL || state->source != source)
        return 0;
    if (source == NULL)
        return 1;
    for (node = source->head.next; node != &source->tail; node = node->next, ++count)
    {
        if (count >= state->count || state->supports[count].object != node->object || state->supports[count].flipped != hd_cable_flipped(node->object))
            return 0;
    }
    return count == state->count;
}

static sint32 hd_cables_sync(HD_CABLES **owner, sint32 reset)
{
    const OBJECT_LIST *source = ski_cable_supports();
    if (!hd_cables_match(*owner, source))
    {
        HD_CABLES *next = hd_cables_create(source);
        if (next == NULL)
            return 0;
        hd_cables_free(*owner);
        *owner = next;
        return 1;
    }
    return hd_cables_capture(*owner, reset);
}

static sint32 hd_cables_draw(HD_CABLES *state, VID_SHADER *shader, const MATRIXF *camera, const HD_MODEL_DRAW *draw)
{
    float uniforms[27][4] = {
        {0},
    };
    uint32 row, column;
    if (state->vertices == 0)
        return 1;
    uint32 output_mask = vid_mask_available() ? VID_MASK_WRITE_CLEAR : 0;
    if (state->material != NULL && state->output_mask != output_mask)
    {
        vid_mat_free(state->material);
        state->material = NULL;
    }
    if (state->material == NULL)
    {
        VID_MATERIAL_DATA *data;
        state->material = vid_mat_create();
        if (state->material == NULL)
            return 0;
        data = vid_mat_data(state->material);
        data->shader = shader;
        data->aux[0] = state->motion;
        data->depth_test = data->depth_write = 1;
        data->mask = output_mask;
        data->surface_write = output_mask ? VID_SURFACE_WITH_COLOR : VID_SURFACE_NONE;
        state->output_mask = output_mask;
        vid_mat_commit(state->material);
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            uniforms[row][column] = camera->m[row][column];
        }
        uniforms[row][3] = camera->t[row];
    }
    uniforms[3][0] = draw->focal_x;
    uniforms[3][1] = draw->focal_y;
    uniforms[3][2] = draw->near_z;
    uniforms[3][3] = 1;
    uniforms[4][0] = draw->far_z;
    uniforms[4][1] = draw->fraction;
    uniforms[4][3] = 1;
    uniforms[5][3] = draw->viewport_width;
    uniforms[6][3] = draw->viewport_height;
    uniforms[10][3] = 32768;
    hd_atmosphere_uniforms(uniforms, draw);
    hd_shadow_uniforms(uniforms, draw);
    vid_uniforms(&uniforms[0][0], 27);
    vid_pass(state->material);
    return vid_submit(state->geometry, NULL, 0, state->vertices);
}

typedef struct HD_OG_REFRESH
{
    uint32 root;
    GpuRasterState raster;
    PSX_RECT display;
    uint32 count;
    sint32 pending, registered;
} HD_OG_REFRESH;

static HD_OG_REFRESH hd_og;

static sint32 hd_og_begin(const PSX_RECT *display)
{
    if (!hd_og.registered)
    {
        if (!gpu_register_packet_range(&hd_og.root, sizeof(hd_og.root)))
            return 0;
        hd_og.registered = 1;
    }
    hd_og.display = *display;
    hd_og.count = 0;
    hd_og.pending = 1;
    return 1;
}

static void hd_og_overlay(const uint32 *ordering)
{
    if (hd_og.pending != 1)
        return;
    if (ordering == NULL || hd_og.count >= 2)
    {
        hd_og.pending = -1;
        return;
    }
    if (hd_og.count == 0)
    {
        hd_og.root = *ordering;
        gpu_export_raster(&hd_og.raster);
    }
    ++hd_og.count;
}

sint32 hd_game_finish_og(const PSX_RECT *source)
{
    GpuRasterState saved;
    PSX_RECT world;
    sint32 valid = 1;
    if (hd_og.pending == 0)
        return 1;
    if (hd_og.pending < 0 || hd_og.count == 0 || source == NULL || source->w != hd_og.display.w || source->h != hd_og.display.h || source->w <= 0 || source->h <= 0 || source->x != hd_og.display.x)
        return 0;
    hd_og.pending = 0;
    world = *source;
    gpu_export_raster(&saved);
    if (MoveImage(&world, hd_og.display.x, hd_og.display.y) != 0)
        return 0;
    /* the split loop already draws its second UI chain onto the completed world
   */
    if (!gpu_restore_raster(&hd_og.raster))
    {
        valid = 0;
    }
    else
        DrawOTag(&hd_og.root);
    if (!gpu_restore_raster(&saved))
        return 0;
    hd_og.count = 0;
    return valid;
}

typedef struct HD_FRAME_PACKET
{
    uint32 root;
    GpuRasterState raster;
    sint32 valid;
    uint32 *terminal;
    SCENE_FLARES *flares;
} HD_FRAME_PACKET;

static struct
{
    HD_FRAME_PACKET ui[2], world[2];
    sint32 registered;
} hd_packets;

typedef struct HD_FROZEN_SCENE
{
    GpuRenderList *pass[2][2];
    PSX_RECT display, world;
    uint32 views;
    SCENE_FLARES *flares[2];
} HD_FROZEN_SCENE;

static HD_FROZEN_SCENE hd_exit_scene;

static struct
{
    sint32 active;
    HD_UI *ui;
    HD_FROZEN_SCENE scene;
    GpuRenderList *menu;
} hd_pause;

static void hd_packets_clear(void)
{
    for (uint32 view = 0; view < 2; ++view)
    {
        flare_snapshot_free(hd_packets.ui[view].flares);
    }
    memset(hd_packets.ui, 0, sizeof(hd_packets.ui));
    memset(hd_packets.world, 0, sizeof(hd_packets.world));
}

static sint32 hd_scene_capture_packet(GpuRenderList *list, HD_FRAME_PACKET *packet)
{
    uint32 terminal = 0;
    sint32 valid;
    if (!packet->valid || !gpu_restore_raster(&packet->raster))
        return 0;
    if (!gpu_render_list_suspend(list))
        return 0;
    if (packet->terminal != NULL)
    {
        /* the terminal is only a native synchronization self-copy of two pixels */
        terminal = *packet->terminal;
        *packet->terminal = 0xFFFFFF;
    }
    DrawOTag(&packet->root);
    if (packet->terminal != NULL)
        *packet->terminal = terminal;
    valid = gpu_render_list_end(list);
    return valid;
}

static void hd_scene_free(HD_FROZEN_SCENE *scene)
{
    uint32 view, pass;
    for (view = 0; view < 2; ++view)
    {
        flare_snapshot_free(scene->flares[view]);
        for (pass = 0; pass < 2; ++pass)
        {
            gpu_render_list_free(scene->pass[view][pass]);
        }
    }
    memset(scene, 0, sizeof(*scene));
}

static sint32 hd_scene_capture(HD_FROZEN_SCENE *scene, const PSX_RECT *display, const PSX_RECT *world, uint32 views, HD_FRAME_PACKET ui[2], HD_FRAME_PACKET geometry[2])
{
    HD_FROZEN_SCENE next = {0};
    GpuRasterState saved;
    uint32 view;
    sint32 valid = 1, raster;
    if (scene == NULL || display == NULL || world == NULL || ui == NULL || geometry == NULL || views == 0 || views > 2 || display->w <= 0 || display->h <= 0 || display->w != world->w || display->h != world->h)
        return 0;
    next.display = *display;
    next.world = *world;
    next.views = views;
    raster = gpu_get_raster();
    gpu_export_raster(&saved);
    gpu_frame_begin();
    gpu_set_raster(1);
    for (view = 0; view < views; ++view)
    {
        next.pass[view][0] = gpu_render_list_create();
        next.pass[view][1] = gpu_render_list_create();
        if (next.pass[view][0] == NULL || next.pass[view][1] == NULL || !hd_scene_capture_packet(next.pass[view][0], &ui[view]) || !hd_scene_capture_packet(next.pass[view][1], &geometry[view]))
        {
            valid = 0;
            break;
        }
        if (ui[view].flares != NULL)
        {
            GpuRasterState destination = ui[view].raster;
            next.flares[view] = flare_snapshot_copy(ui[view].flares, &destination);
            if (next.flares[view] == NULL)
            {
                valid = 0;
                break;
            }
        }
    }
    if (!gpu_restore_raster(&saved))
        valid = 0;
    gpu_set_raster(raster);
    gpu_frame_end();
    if (!valid)
    {
        hd_scene_free(&next);
        return 0;
    }
    hd_scene_free(scene);
    *scene = next;
    return 1;
}

static sint32 hd_scene_draw(const HD_FROZEN_SCENE *scene)
{
    sint32 valid;
    PSX_RECT world;
    if (scene == NULL || scene->views == 0 || scene->views > 2)
        return 0;
    world = scene->world;
    gpu_frame_begin();
    valid = gpu_render_list_replay(scene->pass[0][1]);
    if (valid && scene->views == 2)
        valid = flare_snapshot_draw(scene->flares[1]) && gpu_render_list_replay(scene->pass[1][0]) && gpu_render_list_replay(scene->pass[1][1]);
    if (valid)
        valid = MoveImage(&world, scene->display.x, scene->display.y) == 0;
    if (valid)
        valid = flare_snapshot_draw(scene->flares[0]) && gpu_render_list_replay(scene->pass[0][0]) && (scene->views != 1 || flare_snapshot_flash(scene->flares[0]));
    gpu_frame_end();
    return valid;
}

static sint32 hd_render_offscreen;

typedef struct HD_FLARE_COMMAND
{
    MODEL *model;
    HD_FLARE_CACHE *cache;
    HD_MODEL_DRAW draw;
    float x, y;
    sint32 history_valid;
} HD_FLARE_COMMAND;

typedef struct HD_GAME_VIEW
{
    const OBJECT *camera;
    uint32 projection, logical_height;
    uint32 player_hidden[2];
    MODEL *indicator;
    MATRIXF indicator_matrix;
    const OBJECT *target;
    MODEL *target_model;
    uint32 target_scale;
    MATRIXF light, color, camera_light;
    TEXTURE background;
    RGBC horizon[2];
    float background_top, background_bottom, background_left, background_span;
    HD_FLARE_COMMAND flares[64];
    uint32 flare_count;
    HD_FLARES *flare_visibility;
    HD_FLARES_RESULT flare_result;
    VID_TEXTURE *flare_parameters;
    VID_RECT viewport;
} HD_GAME_VIEW;

static struct
{
    sint32 active, initialized, ui_valid;
    uint32 split, views;
    uint32 current_view;
    uint64 frame;
    float fraction;
    sint32 drawable_width, drawable_height;
    PSX_RECT display;
    HD_GAME_VIEW view[2];
    HD_VRAM vram;
    HD_UI *ui;
#if USE_NET
    HD_UI *labels;
#endif
    HD_TERRAIN *terrain;
    HD_ROADS *roads;
    HD_CABLES *cables;
    HD_BLEND_QUEUE blended;
    VID_SHADER *color, *textured, *terrain_shader, *background_shader, *road_shader, *flash_shader, *mask_shader;
    VID_MATERIAL *flash_material, *mask_material, *copy_material;
    VID_TARGET *scene;
    VID_GEOMETRY *background_geometry;
    VID_MATERIAL *background_material;
    VID_TEXTURE *background_vram;
} hd_game;

static void hd_game_flares_reset(uint32 view)
{
    hd_flares_reset(hd_game.view[view].flare_visibility);
    memset(&hd_game.view[view].flare_result, 0, sizeof(hd_game.view[view].flare_result));
    HD_MODEL_STATE *model;
    for (model = hd_models; model != NULL; model = model->next)
    {
        HD_FLARE_CACHE *cache;
        for (cache = model->flares; cache != NULL; cache = cache->next)
        {
            cache->frame[view] = 0;
        }
    }
}

static HD_FLARE_CACHE *hd_flare_cache(MODEL *model, uint32 primitive, const void *instance)
{
    HD_MODEL_STATE *state = model->hd;
    HD_FLARE_CACHE *cache;
    const MODEL_SOURCE_PRIM *source = state->mesh->elements[primitive].primitive.source;
    for (cache = state->flares; cache != NULL; cache = cache->next)
    {
        if (cache->primitive == primitive && cache->instance == instance)
            return cache;
    }
    cache = calloc(1, sizeof(*cache) + source->argument.run_count * sizeof(uint16));
    if (cache == NULL)
        return NULL;
    cache->primitive = primitive;
    cache->instance = instance;
    if (!hd_model_flare(model, state->resource, source, NULL, cache->pages))
    {
        free(cache);
        return NULL;
    }
    cache->next = state->flares;
    state->flares = cache;
    return cache;
}

static sint32 hd_scene_flare(MODEL *model, uint32 primitive, const void *instance, const HD_MODEL_DRAW *draw)
{
    HD_GAME_VIEW *view = &hd_game.view[hd_game.current_view];
    HD_MODEL_STATE *state = model->hd;
    const HD_MODEL_ELEMENT *element = &state->mesh->elements[primitive];
    uint32 point = element->primitive.source->vertex[0] / 8;
    HD_MODEL_MOTION *motion = state->motion;
    VECTORF local, transformed;
    float scale = ldexpf(1, 16 - (sint32)model->scale), fraction = fminf(1, fmaxf(0, draw->fraction));
    float x, y;
    HD_FLARE_COMMAND *command;
    HD_MODEL_PASS pass = {0};
    HD_FLARE_CACHE *cache;
    if (view->flare_count == 64)
        return 1;
    local = (VECTORF){(float)model->vertices[point].vx, (float)model->vertices[point].vy, (float)model->vertices[point].vz};
    if (motion != NULL)
    {
        const SVECTOR *current = &motion->samples[motion->current * motion->count + point];
        const SVECTOR *previous = &motion->samples[(1 - motion->current) * motion->count + point];
        local = (VECTORF){previous->vx * (1 - fraction) + current->vx * fraction, previous->vy * (1 - fraction) + current->vy * fraction, previous->vz * (1 - fraction) + current->vz * fraction};
    }
    local.vx *= scale;
    local.vy *= scale;
    local.vz *= scale;
    RotTransf(&draw->view, &local, &transformed);
    if (transformed.vz < draw->near_z || transformed.vz > draw->far_z)
        return 1;
    x = 0.5f + transformed.vx * draw->focal_x / (2 * transformed.vz);
    y = 0.5f + transformed.vy * draw->focal_y / (2 * transformed.vz);
    if (!(x >= 0 && x < 1 && y >= 0 && y < 1))
        return 1;
    cache = hd_flare_cache(model, primitive, instance);
    if (cache == NULL)
        return 0;
    command = &view->flares[view->flare_count++];
    command->model = model;
    command->cache = cache;
    command->draw = *draw;
    command->draw.flare_mode = 1;
    command->draw.flare_sample_x = x;
    command->draw.flare_sample_y = y;
    command->x = x;
    command->y = y;
    HD_FLARES_RESULT history = {0};
    hd_flares_read(view->flare_visibility, &history);
    command->history_valid = cache->frame[hd_game.current_view] != 0 && cache->frame[hd_game.current_view] + 1 == hd_game.frame && history.ready;
    command->draw.flare_visibility = command->history_valid ? history.current : NULL;
    command->draw.flare_slot = cache->slot[hd_game.current_view];
    command->draw.flare_ready = command->history_valid;
    cache->frame[hd_game.current_view] = hd_game.frame;
    cache->slot[hd_game.current_view] = view->flare_count - 1;
    pass.shader = hd_game.color;
    pass.depth_test = pass.depth_write = 1;
    pass.mask = vid_mask_available() ? VID_MASK_WRITE_CLEAR : 0;
    pass.surface_write = vid_mask_available() ? VID_SURFACE_WITH_COLOR : VID_SURFACE_NONE;
    pass.opacity = pass.intensity = 1;
    return hd_model_submit_vertices(model, &command->draw, &pass, element->first, 6);
}

static RGBC hd_flare_flash(RGBC sum, const RGBC *color, float x, float y)
{
    sint32 dx = (sint32)floorf(x), dy = (sint32)floorf(y);
    uint32 radius = (uint32)hypotf((float)dx, (float)dy);
    if (radius < 64)
    {
        uint32 weight = 64 - radius;
        uint32 red = sum.r + ((color->r * weight) >> 6);
        uint32 green = sum.g + ((color->g * weight) >> 6);
        uint32 blue = sum.b + ((color->b * weight) >> 6);
        sum.r = red < 255 ? red : 255;
        sum.g = green < 255 ? green : 255;
        sum.b = blue < 255 ? blue : 255;
    }
    return sum;
}

static const char hd_flare_visibility_fragment[] = "uniform sampler2D uAux0;uniform sampler2D uAux1;uniform highp sampler2D "
                                                   "uAux2;"
                                                   "void main(){int slot=int(gl_FragCoord.x),count=int(uParams[0].x);"
                                                   "if(slot==64){uvec3 sum=uvec3(0u);if(uParams[0].y==0.0){for(int "
                                                   "i=0;i<64;++i){if(i>=count)break;vec4 p=texelFetch(uAux2,ivec2(0,i),0);"
                                                   "if(p.w>0.5&&texelFetch(uAux1,ivec2(int(p.z),0),0).r>0.5)sum+=uvec3("
                                                   "texelFetch(uAux2,ivec2(1,i),0).rgb);}}"
                                                   "sum=min(sum,uvec3(255u));outColor=vec4(vec3((sum&248u)|(sum>>5))/"
                                                   "255.0,1.0);return;}"
                                                   "bool visible=false;if(slot<count){ivec2 "
                                                   "p=ivec2(texelFetch(uAux2,ivec2(0,slot),0).xy);vec3 "
                                                   "color=texelFetch(uTex,p,0).rgb;"
                                                   "visible=all(greaterThanEqual(color,vec3(247.5/"
                                                   "255.0)))&&texelFetch(uAux0,p,0).r==0.0;}outColor=vec4(visible?1.0:0.0,0.0,"
                                                   "0.0,1.0);}";

static sint32 hd_game_flares_resolve(HD_GAME_VIEW *view)
{
    if (view->flare_visibility == NULL)
    {
        HD_FLARES_CONFIG config = {0};
        config.width = 65;
        config.height = 1;
        config.format = VID_RGBA8;
        config.shader = hd_shaders[HD_SHADER_FLARE_VISIBILITY];
        config.history_aux = 1;
        view->flare_visibility = hd_flares_create(&config);
    }
    if (view->flare_parameters == NULL)
        view->flare_parameters = vid_tex_create_fmt(2, 64, VID_RGBA32F);
    if (view->flare_visibility == NULL || view->flare_parameters == NULL)
        return 0;
    float *records = (float *)vid_tex_data(view->flare_parameters);
    if (records == NULL)
        return 0;
    memset(records, 0, 2 * 64 * 4 * sizeof(*records));
    for (uint32 index = 0; index < view->flare_count; ++index)
    {
        HD_FLARE_COMMAND *command = &view->flares[index];
        const MODEL_SOURCE_PRIM *source = command->model->hd->mesh->elements[command->cache->primitive].primitive.source;
        float logical_height = command->draw.logical_height;
        float logical_width = logical_height * view->viewport.w / view->viewport.h;
        RGBC flash = hd_flare_flash((RGBC){0}, &source->color, (command->x - 0.5f) * logical_width, (command->y - 0.5f) * logical_height);
        float *record = records + index * 8;
        record[0] = (float)(view->viewport.x + (sint32)(command->x * view->viewport.w));
        record[1] = (float)(hd_game.drawable_height - view->viewport.y - (sint32)(command->y * view->viewport.h) - 1);
        record[2] = (float)command->draw.flare_slot;
        record[3] = (float)command->history_valid;
        record[4] = flash.r;
        record[5] = flash.g;
        record[6] = flash.b;
    }
    vid_tex_commit(view->flare_parameters);
    HD_FLARES_FRAME frame = {0};
    frame.stamp = hd_game.frame;
    frame.texture = vid_target_texture(hd_game.scene);
    frame.aux[0] = vid_target_surface_texture(hd_game.scene);
    frame.aux[2] = view->flare_parameters;
    frame.params[0] = (float)view->flare_count;
    frame.params[1] = (float)hd_game.split;
    return hd_flares_resolve(view->flare_visibility, &frame, &view->flare_result);
}

static sint32 hd_flares_draw(HD_GAME_VIEW *view)
{
    for (uint32 index = 0; index < view->flare_count; ++index)
    {
        HD_FLARE_COMMAND *command = &view->flares[index];
        MODEL *model = command->model;
        const HD_MODEL_ELEMENT *element = &model->hd->mesh->elements[command->cache->primitive];
        const MODEL_SOURCE_PRIM *source = element->primitive.source;
        if (!command->history_valid)
            continue;
        command->draw.flare_mode = 2;
        for (uint32 entry = 0; entry < source->argument.run_count; ++entry)
        {
            HD_MODEL_PASS pass = {0};
            uint32 first = element->first + (entry + 1) * 6;
            pass.shader = hd_game.textured;
            pass.vram = hd_game.vram.image;
            pass.opacity = pass.intensity = 1;
            pass.stp_class = 1;
            if (!hd_model_submit_vertices(model, &command->draw, &pass, first, 6))
                return 0;
            pass.stp_class = 2;
            pass.blend = VID_BLEND_ADD;
            pass.intensity = (command->cache->pages[entry] & 64) != 0 ? 0.25f : 1;
            if (!hd_model_submit_vertices(model, &command->draw, &pass, first, 6))
                return 0;
        }
    }
    return 1;
}

static sint32 hd_flash_draw(void)
{
    HD_GAME_VIEW *view = &hd_game.view[0];
    if (hd_game.split != 0 || !view->flare_result.ready || view->flare_count == 0)
        return 1;
    if (hd_game.flash_material == NULL)
        hd_game.flash_material = vid_mat_create();
    if (hd_game.flash_material == NULL)
        return 0;
    VID_MATERIAL_DATA *data = vid_mat_data(hd_game.flash_material);
    data->shader = hd_game.flash_shader;
    data->texture = view->flare_result.current;
    data->blend = VID_BLEND_ADD;
    vid_mat_commit(hd_game.flash_material);
    vid_uniforms(NULL, 0);
    vid_pass(hd_game.flash_material);
    return vid_submit(hd_game.background_geometry, NULL, 0, 6);
}

static const char hd_background_vertex_shader[] = "layout(location=0) in vec4 aPos;out vec2 vUV;out vec4 vColor;out float "
                                                  "vDepth;out vec2 vFog;\n"
                                                  "void "
                                                  "main(){gl_Position=aPos;vUV=aPos.xy;vColor=vec4(1.0);vDepth=0.0;vFog=vec2("
                                                  "0.0);}\n";

static const char hd_background_fragment_shader[] = "uniform vec4 uDraw[8];\n"
                                                    "uint vidPsxWord(ivec2 p){uvec4 "
                                                    "q=uvec4(round(texelFetch(uTex,p,0)*vec4(31.0,31.0,31.0,1.0)));\n"
                                                    "return q.r|(q.g<<5)|(q.b<<10)|(q.a<<15);}\n" VID_PSX_SAMPLING_GLSL "void main(){vec3 ray=vec3(vUV.x/uDraw[3].x,-vUV.y/uDraw[3].y,1.0);\n"
                                                    "vec3 "
                                                    "direction=vec3(dot(uDraw[0].xyz,ray),dot(uDraw[1].xyz,ray),dot(uDraw[2]."
                                                    "xyz,ray));\n"
                                                    "float distance=abs(direction.z)>0.000001?-uDraw[2].w/direction.z:-1.0;\n"
                                                    "vec2 point=vec2(uDraw[0].w,uDraw[1].w)+distance*direction.xy;\n"
                                                    "vec3 color=point.y<uDraw[3].w?uDraw[4].rgb:uDraw[5].rgb;\n"
                                                    "if(distance>0.0&&uDraw[7].x!=0.0&&point.y>=uDraw[3].z&&point.y<uDraw[3].w)"
                                                    "{\n"
                                                    "vec2 uv=vec2(fract((point.x-uDraw[7].z)/uDraw[7].w),\n"
                                                    "(point.y-uDraw[3].z)/(uDraw[3].w-uDraw[3].z))*(uDraw[6].zw-1.0)+0.5;\n"
                                                    "uint word;vec4 "
                                                    "image=vidPsxSample(uv,uint(uDraw[4].w),uint(uDraw[5].w),ivec4(uDraw[6]),"
                                                    "1u,0u,uDraw[7].y!=0.0,false,word);\n"
                                                    "if(image.a!=0.0)color=image.rgb;}outColor=vec4(color,1.0);}\n";

static sint32 hd_background_draw(const HD_GAME_VIEW *view, const MATRIXF *pose, const HD_MODEL_DRAW *draw)
{
    const float pi = 3.14159265358979323846f;
    MATRIXF matrix = *pose;
    float yaw = atan2f(matrix.m[0][2], matrix.m[2][2]);
    float pitch, pan;
    float uniforms[8][4] = {
        {0},
    };
    uint32 row, column;
    const TEXTURE *texture = &view->background;
    RotMatrixYf(-yaw, &matrix);
    pitch = -atan2f(matrix.m[1][2], matrix.m[2][2]);
    if (fabsf(pitch) > pi * 0.5f)
        pitch = pi - pitch;
    pitch = -pitch;
    RotMatrixXf(pitch, &matrix);
    pan = (float)fmod(yaw * (4096.0f / (2 * pi)) * 5, 4096);
    if (pan < 0)
        pan += 4096;
    matrix.t[0] = pan;
    matrix.t[1] = pitch * (4096.0f / (2 * pi)) * 5;
    matrix.t[2] = -3328;
    if (hd_game.background_material == NULL || hd_game.background_vram != hd_game.vram.image)
    {
        VID_MATERIAL_DATA *data;
        vid_mat_free(hd_game.background_material);
        hd_game.background_material = vid_mat_create();
        if (hd_game.background_material == NULL)
            return 0;
        hd_game.background_vram = hd_game.vram.image;
        data = vid_mat_data(hd_game.background_material);
        data->shader = hd_game.background_shader;
        data->texture = hd_game.vram.image;
        vid_mat_commit(hd_game.background_material);
    }
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            uniforms[row][column] = matrix.m[row][column];
        }
        uniforms[row][3] = matrix.t[row];
    }
    uniforms[3][0] = draw->focal_x;
    uniforms[3][1] = draw->focal_y;
    uniforms[3][2] = view->background_top;
    uniforms[3][3] = view->background_bottom;
    uniforms[4][0] = view->horizon[0].r / 255.0f;
    uniforms[4][1] = view->horizon[0].g / 255.0f;
    uniforms[4][2] = view->horizon[0].b / 255.0f;
    uniforms[4][3] = (float)texture->page;
    uniforms[5][0] = view->horizon[1].r / 255.0f;
    uniforms[5][1] = view->horizon[1].g / 255.0f;
    uniforms[5][2] = view->horizon[1].b / 255.0f;
    uniforms[5][3] = (float)texture->clut;
    uniforms[6][0] = texture->uv.u;
    uniforms[6][1] = texture->uv.v;
    uniforms[6][2] = (float)(((texture->width - 1) & 255) + 1);
    uniforms[6][3] = (float)(((texture->height - 1) & 255) + 1);
    uniforms[7][0] = texture->ready && view->background_bottom > view->background_top && view->background_span > 0;
    uniforms[7][1] = texture->uv.u + uniforms[6][2] <= 256 && texture->uv.v + uniforms[6][3] <= 256;
    uniforms[7][2] = view->background_left;
    uniforms[7][3] = view->background_span;
    vid_uniforms(&uniforms[0][0], 8);
    vid_pass(hd_game.background_material);
    return vid_submit(hd_game.background_geometry, NULL, 0, 6);
}

MATRIXF hd_matrix_float(const MATRIX *source)
{
    MATRIXF matrix = {0};
    uint32 row, column;
    for (row = 0; row < 3; ++row)
    {
        matrix.t[row] = (float)source->t[row];
        for (column = 0; column < 3; ++column)
        {
            matrix.m[row][column] = source->m[row][column] / 4096.0f;
        }
    }
    return matrix;
}

static void hd_matrix_remove_yaw(MATRIXF *matrix)
{
    float x = matrix->m[0][0], z = matrix->m[2][0], y = matrix->m[1][0];
    float length = hypotf(x, z), nx = length > 0 ? x / length : 0, nz = length > 0 ? z / length : 0;
    matrix->m[2][2] = length;
    matrix->m[2][0] = 0;
    matrix->m[1][0] = nx * y - nz * matrix->m[1][2];
    matrix->m[1][2] = nz * y + nx * matrix->m[1][2];
    matrix->m[0][0] = nx * x - nz * matrix->m[0][2];
    matrix->m[0][2] = 0;
}

static sint32 hd_scene_model(MODEL *model, const void *instance, const MATRIXF *matrix, const MATRIXF *camera_light, HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render)
{
    uint32 first = 0;
    if (model == NULL)
    {
        return 1;
    }
    if (!hd_model_prepare(model))
    {
        return 0;
    }
    draw->view = *matrix;
    MulMatrix0f(camera_light, matrix, &draw->light);
    while (first < model->hd->mesh->count)
    {
        uint32 count = 0;
        while (first + count < model->hd->mesh->count && model->hd->mesh->elements[first + count].primitive.format != MODEL_BUILD_FT4_RUN)
        {
            ++count;
        }
        if (count != 0 && !hd_model_render(model, draw, render, first, count))
        {
            return 0;
        }
        first += count;
        if (first < model->hd->mesh->count)
        {
            if (!hd_scene_flare(model, first, instance, draw))
                return 0;
            ++first;
        }
    }
    return 1;
}

static sint32 hd_scene_sun(const MATRIXF *camera, const MATRIXF *camera_light, HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render)
{
    const OBJECT *sun = level_objects.sun_lens_flare;
    VECTORF direction = {level_sun_dir.vx * 64.0f, level_sun_dir.vy * 64.0f, level_sun_dir.vz * 64.0f}, point;
    MATRIXF matrix;
    if (sun == NULL || sun->model == NULL)
        return 1;
    ApplyMatrixf(camera, &direction, &point);
    IdentityMatrixf(&matrix);
    matrix.t[0] = point.vx;
    matrix.t[1] = point.vy;
    matrix.t[2] = point.vz;
    HD_MODEL_DRAW celestial = *draw;
    celestial.atmosphere.enabled = 0;
    celestial.ambient = (VEC3F){0.25f, 0.25f, 0.25f};
    return hd_scene_model(sun->model, sun, &matrix, camera_light, &celestial, render);
}

static sint32 hd_scene_junctions(const MATRIXF *camera, const MATRIXF *camera_light, HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render)
{
    uint32 index;
    for (index = 0; index < road_graph.junction_count; ++index)
    {
        const ROAD_JUNCTION *junction = road_graph.junctions[index];
        VECTORF point, transformed;
        MATRIXF matrix;
        float radius;
        if (junction->model == NULL)
            continue;
        point = (VECTORF){(float)junction->pos.x, (float)junction->pos.y, (float)junction->pos.z};
        RotTransf(camera, &point, &transformed);
        radius = ldexpf((float)junction->model->radius, 16 - (sint32)junction->model->scale);
        if (!hd_sphere_visible(&transformed, radius, draw))
            continue;
        matrix = *camera;
        matrix.t[0] = transformed.vx;
        matrix.t[1] = transformed.vy;
        matrix.t[2] = transformed.vz;
        draw->ambient = (VEC3F){0.25f, 0.25f, 0.25f};
        HD_MODEL_DRAW junction_draw = *draw;
        junction_draw.depth_bias = -16;
        if (!hd_scene_model(junction->model, junction, &matrix, camera_light, &junction_draw, render))
            return 0;
    }
    return 1;
}

static sint32 hd_scene_object(const OBJECT *object, const MATRIXF *parent, const MATRIXF *flat, const MATRIXF *camera_light, HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render, const HD_GAME_VIEW *view, sint32 root)
{
    MATRIXF local, composed, alternate, *selected = &composed;
    uint32 flags = object->flags;
    const OBJECT *child;
    if (root)
    {
        if (view != NULL)
        {
            for (uint32 player = 0; player < 2; ++player)
            {
                if (level_objects.player[player] != NULL && object == &level_objects.player[player]->rigid.object)
                    flags = (flags & ~2u) | view->player_hidden[player];
            }
        }
        if ((flags & 2) != 0)
        {
            return 1;
        }
    }
    if (!hd_transform_read(&object->hd_transform, draw->fraction, &local))
    {
        return 0;
    }
    CompMatrixf(parent, &local, &composed);
    if (root)
    {
        float radius = fmaxf(object->hd_previous_extent, object->hd_current_extent) * hd_camera_radius_scale(parent);
        VECTORF center = {composed.t[0], composed.t[1], composed.t[2]};
        if (!hd_sphere_visible(&center, radius, draw))
        {
            return 1;
        }
    }
    if ((flags & 16) != 0)
    {
        if ((flags & 0x400) != 0)
        {
            alternate = local;
            memcpy(alternate.t, composed.t, sizeof(alternate.t));
            selected = &alternate;
        }
        else if (matrix_get_scale_hint(&object->matrix) != 0)
            hd_matrix_remove_yaw(&composed);
        else
            memcpy(composed.m, flat->m, sizeof(composed.m));
    }
    if (root)
        draw->ambient = (VEC3F){0.25f, 0.25f, 0.25f};
    if (root && (flags & 0x2000) != 0)
    {
        uint32 x = (uint32)(object->pos.x / 65536), z = (uint32)(object->pos.z / 65536);
        const TERRAIN_ZONE *zone = terrain_zone_at(x, z);
        float brightness = ((zone->height_light[x & 63][z & 63] & 0xF800) >> 8) / 256.0f;
        draw->ambient = (VEC3F){brightness, brightness, brightness};
    }
    if (!hd_scene_model(object->model, object, selected, camera_light, draw, render))
        return 0;
    for (child = object->child; child != NULL; child = child->next)
    {
        if (!hd_scene_object(child, &composed, flat, camera_light, draw, render, view, 0))
            return 0;
    }
    /* depth shadows replace the original vehicle blob in HD only */
    if (root && (flags & 8) != 0 && object->slot.ground != NULL && !(draw->shadows && object->type == &vehicle_type))
    {
        MATRIXF ground, matrix;
        if (object->slot.ground->hd == NULL || !hd_transform_read(&object->slot.ground->hd->transform, draw->fraction, &ground))
            return 0;
        CompMatrixf(parent, &ground, &matrix);
        if (!hd_scene_model(object->slot.ground->model, object, &matrix, camera_light, draw, render))
        {
            return 0;
        }
    }
    return 1;
}

static sint32 hd_scene_list(const OBJECT_LIST *list, const MATRIXF *camera, const MATRIXF *flat, const MATRIXF *camera_light, HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render, const HD_GAME_VIEW *view)
{
    const OBJECT_NODE *node;
    for (node = list->head.next; node != NULL && node->next != NULL; node = node->next)
    {
        if (!hd_scene_object(node->object, camera, flat, camera_light, draw, render, view, 1))
        {
            return 0;
        }
    }
    return 1;
}

static sint32 hd_scene_tree(const OBJECT_TREE *tree, const HD_VIEW_BOUNDS *bounds, const MATRIXF *camera, const MATRIXF *flat, const MATRIXF *camera_light, HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render, const HD_GAME_VIEW *view)
{
    if (tree == NULL || tree->kind >= 3)
    {
        return 1;
    }
    if (tree->kind == 0)
    {
        return hd_scene_list(&tree->objects, camera, flat, camera_light, draw, render, view);
    }
    float minimum = tree->kind == 1 ? bounds->min_x : bounds->min_z;
    float maximum = tree->kind == 1 ? bounds->max_x : bounds->max_z;
    float split = (float)(sint32)tree->branch.split;
    return (minimum >= split || hd_scene_tree(tree->branch.child[0], bounds, camera, flat, camera_light, draw, render, view)) && (split >= maximum || hd_scene_tree(tree->branch.child[1], bounds, camera, flat, camera_light, draw, render, view));
}

static struct
{
    sint32 active, valid, started, ui_valid;
    HD_BITMAP *background;
    HD_UI *ui;
    GpuRenderList *commands;

    struct
    {
        HD_BITMAP *image;
        PSX_RECT rectangle;
    } layers[16];

    struct
    {
        OBJECT *object;
        PSX_RECT rectangle;
        MATRIXF camera, camera_light, color;
        uint32 projection;
        sint32 center_x, center_y;
        CAMERA_VIEW source_camera;
        LIGHTING_STATE source_lighting;
        HD_UI *overlay;
        GpuRenderList *overlay_commands;
        sint32 overlay_valid, clear, layered, node_tree;
        uint32 ambient;
        PSX_RECT native_surface;
        uint32 background;
    } previews[8];

    uint32 order[8];
    sint32 order_valid;
} hd_menu;

static struct
{
    HD_BITMAP *badge, *image;
    PSX_RECT badge_rect, image_rect;
    HD_UI *ui[5];
    GpuRenderList *commands[5];
    VID_TEXTURE *textures[5];
    uint32 layer;
    sint32 started, active, collecting, valid, dirty;
} hd_loading;

static struct
{
    VID_TARGET *screen, *snapshot;
    VID_GEOMETRY *geometry;
    VID_SHADER *shader;
    VID_MATERIAL *material;
    sint32 width, height, screen_ready, valid, screen_masked;
    float aspect;
} hd_feedback;

static sint32 hd_screen_begin(sint32 width, sint32 height, sint32 masked)
{
    if (hd_feedback.screen == NULL || hd_feedback.screen_masked != masked)
    {
        vid_target_free(hd_feedback.screen);
        hd_feedback.screen = masked ? vid_target_create_masked_surface() : vid_target_create();
        hd_feedback.screen_masked = masked;
        hd_feedback.screen_ready = 0;
    }
    if (hd_feedback.screen == NULL || !vid_begin(0, 0, 0))
        return 0;
    hd_feedback.screen_ready = 0;
    if (!(hd_render_offscreen ? vid_target_select_offscreen(hd_feedback.screen) : vid_target_select(hd_feedback.screen)))
    {
        vid_cancel();
        return 0;
    }
    hd_feedback.width = width;
    hd_feedback.height = height;
    return 1;
}

static sint32 hd_screen_end(void)
{
    sint32 result = vid_end();
    hd_feedback.screen_ready = result;
    return result;
}

void hd_transition_clear(void)
{
    hd_feedback.valid = 0;
}

static const char hd_transition_vertex_shader[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;"
                                                  "uniform vec4 uDraw[5];out vec2 vUV;out vec4 vColor;out float vDepth;out "
                                                  "vec2 vFog;"
                                                  "void main(){vec3 p=vec3(aPos.x*uDraw[3].z,aPos.y,0.0);"
                                                  "p=vec3(dot(uDraw[0].xyz,p)+uDraw[0].w,dot(uDraw[1].xyz,p)+uDraw[1].w,dot("
                                                  "uDraw[2].xyz,p)+uDraw[2].w);"
                                                  "gl_Position=vec4(p.x*uDraw[3].x,-p.y*uDraw[3].y,p.z-2.0,p.z);"
                                                  "vUV=vec2(aUV.x/320.0,1.0-aUV.y/"
                                                  "240.0);vColor=vec4(1.0);vDepth=0.0;vFog=vec2(0.0);}";

sint32 hd_transition_capture(void)
{
    static const sint16 points[6][2] = {
        {0,   0  },
        {320, 0  },
        {0,   240},
        {320, 0  },
        {320, 240},
        {0,   240},
    };
    VID_MATERIAL_DATA *data;
    if (!hd_feedback.screen_ready || hd_feedback.width <= 0 || hd_feedback.height <= 0)
        return 0;
    hd_feedback.valid = 0;
    if (hd_feedback.snapshot == NULL)
        hd_feedback.snapshot = vid_target_create();
    if (hd_feedback.shader == NULL)
        hd_feedback.shader = hd_shaders[HD_SHADER_TRANSITION];
    if (hd_feedback.geometry == NULL)
    {
        VID_VERTEX16 *vertices;
        uint32 index;
        hd_feedback.geometry = vid_mesh_create_16(6);
        if (hd_feedback.geometry == NULL)
            return 0;
        vertices = vid_mesh_data_16(hd_feedback.geometry);
        if (vertices == NULL)
            return 0;
        for (index = 0; index < 6; ++index)
        {
            vertices[index] = (VID_VERTEX16){0};
            vertices[index].pos[0] = points[index][0] - 160;
            vertices[index].pos[1] = points[index][1] - 120;
            vertices[index].uv[0] = points[index][0];
            vertices[index].uv[1] = points[index][1];
        }
        vid_mesh_commit(hd_feedback.geometry);
        vid_mesh_static(hd_feedback.geometry);
    }
    if (hd_feedback.material == NULL)
        hd_feedback.material = vid_mat_create();
    if (hd_feedback.snapshot == NULL || hd_feedback.shader == NULL || hd_feedback.material == NULL || !vid_target_copy(hd_feedback.snapshot, hd_feedback.screen))
        return 0;
    data = vid_mat_data(hd_feedback.material);
    data->texture = vid_target_texture(hd_feedback.snapshot);
    data->shader = hd_feedback.shader;
    vid_mat_commit(hd_feedback.material);
    hd_feedback.aspect = (float)hd_feedback.width / hd_feedback.height;
    hd_feedback.valid = 1;
    return 1;
}

static sint32 hd_feedback_present(float ticks, float subtract)
{
    MATRIXF rotation;
    VECTORF angles;
    VID_RECT viewport;
    sint32 width, height;
    uint32 row, column;
    float uniforms[5][4] = {0}, scale;
    if (!hd_feedback.valid || !isfinite(ticks) || ticks < 0 || ticks > 128)
        return 0;
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
        return 1;
    viewport = (VID_RECT){0, 0, width, height};
    if ((float)width / height > hd_feedback.aspect)
    {
        viewport.w = (sint32)(height * hd_feedback.aspect);
        viewport.x = (width - viewport.w) / 2;
    }
    else
    {
        viewport.h = (sint32)(width / hd_feedback.aspect);
        viewport.y = (height - viewport.h) / 2;
    }
    if (viewport.w <= 0 || viewport.h <= 0)
        return 1;
    scale = hd_feedback.aspect * 0.75f;
    angles = (VECTORF){ticks * 34 * (6.28318530718f / 4096), ticks * 68 * (6.28318530718f / 4096), 0};
    RotMatrixYXZf(&angles, &rotation);
    for (row = 0; row < 3; ++row)
    {
        for (column = 0; column < 3; ++column)
        {
            uniforms[row][column] = rotation.m[row][column];
        }
    }
    uniforms[0][3] = -ticks * scale;
    uniforms[1][3] = -ticks;
    uniforms[2][3] = ticks * 4 + 256;
    uniforms[3][0] = 256 / (160 * scale);
    uniforms[3][1] = 256.0f / 120;
    uniforms[3][2] = scale;
    uniforms[3][3] = (128 - ticks) / 128;
    uniforms[4][0] = uniforms[4][1] = uniforms[4][2] = subtract;
    if (!vid_begin(0, 0, 0))
        return 0;
    vid_viewport(viewport);
    vid_uniforms(&uniforms[0][0], 5);
    vid_pass(hd_feedback.material);
    if (!vid_submit(hd_feedback.geometry, NULL, 0, 6))
    {
        vid_cancel();
        return 0;
    }
    return vid_end();
}

sint32 hd_transition_present(float ticks)
{
    return hd_feedback_present(ticks, 0);
}

sint32 hd_fade_present(float fields)
{
    if (!isfinite(fields) || fields < 0 || fields > 16)
        return 0;
    return hd_feedback_present(0, fields * (2.0f / 31));
}

static void hd_game_free(void)
{
    vid_cancel();
    hd_loading_end();
    hd_menu_end();
    vid_mat_free(hd_feedback.material);
    vid_mesh_free(hd_feedback.geometry);
    vid_target_free(hd_feedback.snapshot);
    vid_target_free(hd_feedback.screen);
    memset(&hd_feedback, 0, sizeof(hd_feedback));
    hd_ui_free(hd_pause.ui);
    hd_scene_free(&hd_pause.scene);
    hd_scene_free(&hd_exit_scene);
    hd_packets_clear();
    gpu_render_list_free(hd_pause.menu);
    memset(&hd_pause, 0, sizeof(hd_pause));
    if (hd_game.active)
        gpu_set_draw_observer(NULL, NULL);
    while (hd_bitmaps != NULL)
    {
        hd_bitmap_free(hd_bitmaps);
    }
    while (hd_grounds != NULL)
    {
        hd_ground_detach(hd_grounds->owner);
    }
    while (hd_models != NULL)
    {
        hd_model_detach(hd_models->owner);
    }
    hd_terrain_free(hd_game.terrain);
    hd_roads_free(hd_game.roads);
    hd_cables_free(hd_game.cables);
    vid_mat_free(hd_game.background_material);
    vid_mat_free(hd_game.flash_material);
    vid_mat_free(hd_game.copy_material);
    vid_target_free(hd_game.scene);
    for (uint32 index = 0; index < 2; ++index)
    {
        HD_GAME_VIEW *view = &hd_game.view[index];
        hd_flares_free(view->flare_visibility);
        vid_tex_free(view->flare_parameters);
    }
    vid_mat_free(hd_game.mask_material);
    vid_mesh_free(hd_game.background_geometry);
    free(hd_game.blended.commands);
    hd_ui_free(hd_game.ui);
#if USE_NET
    hd_ui_free(hd_game.labels);
#endif
    hd_vram_free(&hd_game.vram);
    memset(&hd_game, 0, sizeof(hd_game));
    vid_target_free(hd_shadows.depth);
    vid_tex_free(hd_shadows.records);
    memset(&hd_shadows, 0, sizeof(hd_shadows));
    for (uint32 index = 0; index < HD_SHADER_COUNT; ++index)
    {
        vid_shader_free(hd_shaders[index]);
        hd_shaders[index] = NULL;
    }
    hd_shaders_ready = 0;
    hd_og.pending = 0;
}

sint32 hd_shaders_initialize(void)
{
    if (hd_shaders_ready)
        return 1;
    hd_shaders[HD_SHADER_MODEL_COLOR] = vid_shader_create(hd_model_vertex_shader, hd_model_color_fragment);
    hd_shaders[HD_SHADER_MODEL_TEXTURE] = vid_shader_create(hd_model_vertex_shader, hd_model_texture_fragment);
    hd_shaders[HD_SHADER_UI] = vid_shader_create(hd_ui_vertex_shader, hd_ui_fragment_shader);
    hd_shaders[HD_SHADER_BITMAP] = vid_shader_create(hd_bitmap_vertex_shader, "void main(){outColor=vec4(texture(uTex,vUV).rgb,1.0);}");
    hd_shaders[HD_SHADER_TRANSITION] = vid_shader_create(hd_transition_vertex_shader,
                                                         "uniform vec4 uDraw[5];void main(){vec3 "
                                                         "c=texture(uTex,vUV).rgb;if(all(equal(c,vec3(0.0))))discard;outColor="
                                                         "vec4(max(c*uDraw[3].w-uDraw[4].rgb,vec3(0.0)),1.0);}");
    hd_shaders[HD_SHADER_TERRAIN] = vid_shader_create(hd_terrain_vertex_shader, hd_terrain_texture_fragment);
    hd_shaders[HD_SHADER_ROAD] = vid_shader_create(hd_road_vertex_shader, hd_ground_texture_fragment);
    hd_shaders[HD_SHADER_FLASH] = vid_shader_create(NULL, "void main(){outColor=texelFetch(uTex,ivec2(64,0),0);}");
    hd_shaders[HD_SHADER_MASK] = vid_shader_create(NULL,
                                                   "layout(location=1) out vec4 sourceMask;void "
                                                   "main(){outColor=vec4(0.0);sourceMask=vec4(1.0);}");
    hd_shaders[HD_SHADER_BACKGROUND] = vid_shader_create(hd_background_vertex_shader, hd_background_fragment_shader);
    hd_shaders[HD_SHADER_SHADOW] = vid_shader_create(hd_model_vertex_shader, hd_model_shadow_fragment);
    hd_shaders[HD_SHADER_FLARE_VISIBILITY] = vid_shader_create(NULL, hd_flare_visibility_fragment);
    hd_shaders[HD_SHADER_COPY] = vid_shader_create(NULL, "void main(){outColor=texelFetch(uTex,ivec2(gl_FragCoord.xy),0);}");
    for (uint32 index = 0; index < HD_SHADER_COUNT; ++index)
    {
        if (hd_shaders[index] == NULL)
        {
            for (uint32 release = 0; release < HD_SHADER_COUNT; ++release)
            {
                vid_shader_free(hd_shaders[release]);
                hd_shaders[release] = NULL;
            }
            return 0;
        }
    }
    hd_shaders_ready = 1;
    xport_set_cleanup(hd_game_free);
    return 1;
}

static sint32 hd_common_prepare(void)
{
    if (hd_game.initialized)
        return 1;
    hd_game.ui = hd_ui_create();
    hd_game.color = hd_shaders[HD_SHADER_MODEL_COLOR];
    hd_game.textured = hd_shaders[HD_SHADER_MODEL_TEXTURE];
    hd_game.terrain_shader = hd_shaders[HD_SHADER_TERRAIN];
    hd_game.road_shader = hd_shaders[HD_SHADER_ROAD];
    hd_game.flash_shader = hd_shaders[HD_SHADER_FLASH];
    hd_game.mask_shader = hd_shaders[HD_SHADER_MASK];
    hd_game.mask_material = vid_mat_create();
    hd_game.background_shader = hd_shaders[HD_SHADER_BACKGROUND];
    hd_game.background_geometry = vid_mesh_create(6);
    if (hd_game.ui != NULL)
        hd_game.ui->layout_width = 320;
    if (hd_game.ui == NULL || hd_game.color == NULL || hd_game.textured == NULL || hd_game.terrain_shader == NULL || hd_game.road_shader == NULL || hd_game.flash_shader == NULL || hd_game.mask_shader == NULL || hd_game.mask_material == NULL || hd_game.background_shader == NULL || hd_game.background_geometry == NULL)
    {
        hd_game_free();
        XASSERT(0);
        return 0;
    }
    {
        VID_MATERIAL_DATA *data = vid_mat_data(hd_game.mask_material);
        data->shader = hd_game.mask_shader;
        data->mask = VID_MASK_TEST_SET;
        data->surface_write = VID_SURFACE_ONLY;
        vid_mat_commit(hd_game.mask_material);
        static const float points[6][2] = {
            {-1, -1},
            {1,  -1},
            {-1, 1 },
            {1,  -1},
            {1,  1 },
            {-1, 1 },
        };
        VID_VERTEX *vertices = vid_mesh_data(hd_game.background_geometry);
        uint32 vertex;
        for (vertex = 0; vertex < 6; ++vertex)
        {
            vertices[vertex] = (VID_VERTEX){0};
            vertices[vertex].pos[0] = points[vertex][0];
            vertices[vertex].pos[1] = points[vertex][1];
            vertices[vertex].pos[3] = 1;
        }
        vid_mesh_commit(hd_game.background_geometry);
        vid_mesh_static(hd_game.background_geometry);
    }
    hd_game.initialized = 1;
    xport_set_cleanup(hd_game_free);
    return 1;
}

sint32 hd_game_mode(sint32 active)
{
    HD_FROZEN_SCENE scene = {0};
    const HD_FROZEN_SCENE *source = &hd_exit_scene;
    sint32 valid;
    if (active == hd_game.active)
        return 0;
    if (!active)
    {
        if (source->views == 0)
        {
            if (!hd_scene_capture(&scene, &hd_game.display, &video_state.disp_env[1 - video_state.scene_buffer_idx].disp, hd_game.views, hd_packets.ui, hd_packets.world))
                return -1;
            source = &scene;
        }
        gpu_set_raster(1);
        valid = hd_scene_draw(source);
        hd_scene_free(&scene);
        if (!valid)
        {
            gpu_set_raster(!hd_game.active);
            return -1;
        }
    }
    hd_game.active = active;
    hd_game.fraction = 1;
    gpu_set_raster(!active);
    hd_og.pending = 0;
    hd_game_flares_reset(0);
    hd_game_flares_reset(1);
    return 1;
}

sint32 hd_game_begin(uint32 split, const DISPENV *display, sint32 active)
{
    sint32 changed = active != hd_game.active;
    hd_scene_free(&hd_exit_scene);
    if (changed && !active && !hd_og_begin(&display->disp))
    {
        XASSERT(0);
        return -1;
    }
    if (active)
        hd_og.pending = 0;
    if (changed || split != hd_game.split)
    {
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
    }
    if (!hd_common_prepare())
        return -1;
    if (hd_game.terrain == NULL)
    {
        hd_game.terrain = hd_terrain_create(hd_game.terrain_shader);
        if (hd_game.terrain == NULL)
        {
            XASSERT(0);
            return -1;
        }
    }
    if (hd_game.roads == NULL)
    {
        hd_game.roads = hd_roads_create(hd_game.road_shader);
        if (hd_game.roads == NULL)
        {
            XASSERT(0);
            return -1;
        }
    }
    if (hd_game.cables == NULL && !hd_cables_sync(&hd_game.cables, 1))
    {
        XASSERT(0);
        return -1;
    }
    if (!hd_packets.registered)
    {
        uint32 index;
        for (index = 0; index < 2; ++index)
        {
            if (!gpu_register_packet_range(&hd_packets.ui[index].root, sizeof(uint32)) || !gpu_register_packet_range(&hd_packets.world[index].root, sizeof(uint32)))
                return -1;
        }
        hd_packets.registered = 1;
    }
    hd_packets_clear();
    hd_game.active = active;
    if (!active)
        hd_game.fraction = 1;
    hd_game.split = split;
    hd_game.display = display->disp;
    hd_game.views = 0;
    hd_game.ui_valid = 1;
    hd_ui_clear(hd_game.ui);
    gpu_set_raster(!active);
    return changed;
}

void hd_game_reset_camera(const OBJECT *camera)
{
    uint32 view;
    for (view = 0; view < 2; ++view)
    {
        if (hd_game.view[view].camera == camera)
            hd_game_flares_reset(view);
    }
}

void hd_game_view(uint32 index, const OBJECT *camera, uint32 projection, uint32 logical_height)
{
    HD_GAME_VIEW *view;
    uint32 player;
    XASSERT(index < 2);
    view = &hd_game.view[index];
    if (view->camera != camera || view->projection != projection || view->logical_height != logical_height)
        hd_game_flares_reset(index);
    view->camera = camera;
    view->indicator = NULL;
    view->target = NULL;
    view->projection = projection;
    view->logical_height = logical_height;
    view->light = hd_matrix_float(&lighting.world);
    view->color = hd_matrix_float(&lighting.color);
    view->background = background_tex;
    view->horizon[0] = level_colors.horizon[0];
    view->horizon[1] = level_colors.horizon[1];
    view->background_top = background_vertices[0][0].vy;
    view->background_bottom = background_vertices[1][0].vy;
    view->background_left = background_vertices[0][0].vx;
    view->background_span = background_vertices[0][1].vx - background_vertices[0][0].vx;
    for (player = 0; player < 2; ++player)
    {
        view->player_hidden[player] = level_objects.player[player] != NULL ? level_objects.player[player]->rigid.object.flags & 2 : 0;
    }
    hd_game.views = index + 1;
}

sint32 hd_game_target(const OBJECT *target, MODEL *model, uint32 scale)
{
    if (!hd_game.active || !hd_game.views || hd_game.views > 2 || !target->hd_transform.valid)
        return 0;
    HD_GAME_VIEW *view = &hd_game.view[hd_game.views - 1];
    view->target = target;
    view->target_model = model;
    view->target_scale = scale;
    return 1;
}

static sint32 hd_target_matrix(const HD_GAME_VIEW *view, float fraction, MATRIXF *marker)
{
    MATRIXF camera, world, point;
    float scale = view->target_scale / 256.0f;
    if (scale <= 0 || !hd_object_world_matrix(view->target, fraction, &world) || !hd_camera_view_matrix(view->camera, fraction, &camera))
        return 0;
    CompMatrixf(&camera, &world, &point);
    if (point.t[2] <= 0)
        return 0;
    float angle = scale * 3.14159265f;
    float size = view->target->extent / 1048576.0f;
    marker->m[0][0] = marker->m[1][1] = cosf(angle) * size;
    marker->m[1][0] = sinf(angle) * size;
    marker->m[0][1] = -marker->m[1][0];
    marker->m[2][2] = 1;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        marker->t[axis] = point.t[axis] * scale;
    }
    return 1;
}

void hd_game_indicator(MODEL *model, const MATRIX *matrix)
{
    if (hd_game.views == 0 || hd_game.views > 2)
        return;
    HD_GAME_VIEW *view = &hd_game.view[hd_game.views - 1];
    view->indicator = model;
    view->indicator_matrix = hd_matrix_float(matrix);
}

static void hd_game_ui_observe(void *context, const GpuDrawPrimitive *source)
{
    GpuDrawPrimitive primitive;
    uint32 index;
    sint32 page_y;
    if (source == NULL)
    {
        return;
    }
    primitive = *source;
    if (hd_game.display.h <= 0)
    {
        hd_game.ui_valid = 0;
        return;
    }
    /* split UI can target either source page before the completed frame is shown
   */
    page_y = primitive.clip[1] / hd_game.display.h * hd_game.display.h;
    for (index = 0; index < primitive.count; ++index)
    {
        primitive.vertex[index].x -= hd_game.display.x;
        primitive.vertex[index].y -= page_y;
    }
    primitive.clip[0] -= hd_game.display.x;
    primitive.clip[2] -= hd_game.display.x;
    primitive.clip[1] -= page_y;
    primitive.clip[3] -= page_y;
    if (!hd_ui_append(context != NULL ? context : hd_game.ui, &primitive))
        hd_game.ui_valid = 0;
}

void hd_game_ui(const uint32 *first, const uint32 *end)
{
    uint32 index = hd_game.views - 1;
    hd_og_overlay(first);
    if (index >= 2 || first == NULL)
    {
        hd_game.ui_valid = 0;
        return;
    }
    hd_packets.ui[index].root = *first;
    gpu_export_raster(&hd_packets.ui[index].raster);
    hd_packets.ui[index].valid = 1;
    gpu_set_draw_observer(hd_game_ui_observe, hd_game.ui);
    gpu_set_draw_observer_section(first, end);
}

void hd_game_flares(SCENE_FLARES *snapshot)
{
    uint32 index = hd_game.split != 0 ? 2 - hd_game.views : 0;
    /* split UI is submitted over the other completed world viewport */
    if (index >= 2)
    {
        flare_snapshot_free(snapshot);
        XASSERT(0);
        return;
    }
    flare_snapshot_free(hd_packets.ui[index].flares);
    hd_packets.ui[index].flares = snapshot;
}

void hd_game_ui_end(void)
{
    gpu_set_draw_observer(NULL, NULL);
}

void hd_game_world(const uint32 *ordering)
{
    uint32 index = hd_game.views - 1;
    if (index >= 2 || !hd_packets.ui[index].valid || ordering == NULL)
        return;
    hd_packets.world[index].root = *ordering;
    hd_packets.world[index].terminal = (uint32 *)ordering - 4095;
    gpu_export_raster(&hd_packets.world[index].raster);
    hd_packets.world[index].valid = 1;
}

sint32 hd_game_active(void)
{
    return hd_game.active;
}

sint32 hd_world_snapshot(uint64 tick, sint32 reset)
{
    uint32 index;
    if ((hd_game.terrain != NULL && !hd_terrain_capture(hd_game.terrain, reset)) || (hd_game.roads != NULL && !hd_roads_capture(hd_game.roads, reset)))
        return 0;
    if (hd_game.cables != NULL)
    {
        if (!hd_cables_sync(&hd_game.cables, reset))
            return 0;
        for (index = 0; index < hd_game.cables->count; ++index)
        {
            if (!hd_object_capture(hd_game.cables->supports[index].object, tick, reset))
                return 0;
        }
    }
    for (index = 0; index < road_graph.junction_count; ++index)
    {
        if (!hd_model_capture_tick(road_graph.junctions[index]->model, tick, reset))
            return 0;
    }
    if (level_objects.sun_lens_flare != NULL && !hd_model_capture_tick(level_objects.sun_lens_flare->model, tick, reset))
        return 0;
    return 1;
}

static sint32 hd_shadow_projection(MATRIXF *projection, const VEC3F *center, const VEC3F *sun, float radius)
{
    VEC3F ray = {-sun->x, -sun->y, -sun->z}, right, up;
    float length = sqrtf(ray.x * ray.x + ray.y * ray.y + ray.z * ray.z);
    if (!(length > 0) || !(radius > 0))
        return 0;
    ray.x /= length;
    ray.y /= length;
    ray.z /= length;
    right = (VEC3F){ray.z, 0, -ray.x};
    length = hypotf(right.x, right.z);
    if (length < 0.0001f)
        right = (VEC3F){1, 0, 0};
    else
    {
        right.x /= length;
        right.z /= length;
    }
    up = (VEC3F){ray.y * right.z - ray.z * right.y, ray.z * right.x - ray.x * right.z, ray.x * right.y - ray.y * right.x};
    VEC3F basis[3] = {right, up, ray};
    for (uint32 row = 0; row < 3; ++row)
    {
        float extent = row == 2 ? radius * 4 : radius;
        float offset = basis[row].x * center->x + basis[row].y * center->y + basis[row].z * center->z;
        if (row < 2)
        {
            float texel = 2 * radius / HD_SHADOW_SIZE;
            offset = floorf(offset / texel + 0.5f) * texel;
        }
        projection->m[row][0] = basis[row].x / extent;
        projection->m[row][1] = basis[row].y / extent;
        projection->m[row][2] = basis[row].z / extent;
        projection->t[row] = -offset / extent;
    }
    return 1;
}

static sint32 hd_shadow_object(const OBJECT *object, const MATRIXF *parent, HD_MODEL_DRAW *draw, sint32 root)
{
    MATRIXF local, world;
    if ((object->flags & 16) != 0)
        return 1;
    /* first-person visibility only hides color; body and wheels remain casters */
    if (root)
    {
        if (!hd_object_world_matrix(object, draw->fraction, &world))
            return 0;
    }
    else
    {
        if (!hd_transform_read(&object->hd_transform, draw->fraction, &local))
            return 0;
        CompMatrixf(parent, &local, &world);
    }
    MODEL *model = object->model;
    if (model != NULL)
    {
        if (!hd_model_prepare(model))
            return 0;
        MATRIXF projection = draw->view;
        CompMatrixf(&projection, &world, &draw->view);
        for (uint32 index = 0; index < model->hd->mesh->count; ++index)
        {
            const HD_MODEL_ELEMENT *element = &model->hd->mesh->elements[index];
            uint32 semi = element->primitive.source->color.code & 2;
            if (element->count != 3 || (!element->textured && semi))
                continue;
            HD_MODEL_PASS pass = {0};
            pass.shader = hd_shaders[HD_SHADER_SHADOW];
            pass.vram = hd_game.vram.image;
            pass.depth_test = pass.depth_write = 1;
            pass.opacity = pass.intensity = 1;
            pass.stp_class = semi ? 1 : 0;
            uint32 run = 1;
            while (index + run < model->hd->mesh->count)
            {
                const HD_MODEL_ELEMENT *next = &model->hd->mesh->elements[index + run];
                if (next->count != 3 || (next->primitive.source->color.code & 2) != semi || (semi && !next->textured))
                    break;
                ++run;
            }
            if (!hd_model_submit(model, draw, &pass, index, run))
                return 0;
            index += run - 1;
        }
        draw->view = projection;
    }
    for (const OBJECT *child = object->child; child != NULL; child = child->next)
    {
        if (!hd_shadow_object(child, &world, draw, 0))
            return 0;
    }
    return 1;
}

static sint32 hd_shadows_capture(float fraction)
{
    const OBJECT_NODE *node;
    VEC3F sun = {(float)level_sun_dir.vx, (float)level_sun_dir.vy, (float)level_sun_dir.vz};
    hd_shadows.ready = 0;
    hd_shadows.count = 0;
    if (sun.x == 0 && sun.y == 0 && sun.z == 0)
        return 1;
    for (node = object_active.head.next; node != NULL && node->next != NULL; node = node->next)
    {
        const OBJECT *object = node->object;
        if (object->type != &vehicle_type)
            continue;
        if (hd_shadows.count == HD_SHADOW_CARS)
            break;
        MATRIXF world;
        if (!hd_object_world_matrix(object, fraction, &world))
            return 0;
        VEC3F center = {world.t[0], world.t[1], world.t[2]};
        /* power-of-two footprints keep texel density stable across animation and
     * LOD */
        float radius = 65536, extent = fmaxf(object->hd_previous_extent, object->hd_current_extent) * 1.25f;
        while (radius < extent)
        {
            radius *= 2;
        }
        if (!hd_shadow_projection(&hd_shadows.projection[hd_shadows.count], &center, &sun, radius))
            return 0;
        hd_shadows.caster[hd_shadows.count++] = object;
    }
    if (hd_shadows.count == 0)
        return 1;
    if (hd_shadows.depth == NULL)
        hd_shadows.depth = vid_target_create_depth_array(HD_SHADOW_SIZE, HD_SHADOW_CARS);
    if (hd_shadows.records == NULL)
        hd_shadows.records = vid_tex_create_fmt(4, HD_SHADOW_CARS, VID_RGBA32F);
    if (hd_shadows.depth == NULL || hd_shadows.records == NULL)
        return 0;
    float *records = (float *)vid_tex_data(hd_shadows.records);
    if (records == NULL || !vid_begin(0, 0, 0))
        return 0;
    memset(records, 0, sizeof(float) * 4 * 4 * HD_SHADOW_CARS);
    for (uint32 layer = 0; layer < hd_shadows.count; ++layer)
    {
        HD_MODEL_DRAW draw = {0};
        draw.view = hd_shadows.projection[layer];
        draw.fraction = fraction;
        draw.near_z = draw.focal_x = draw.focal_y = 1;
        draw.far_z = 2;
        draw.shadow_depth = 1;
        if (!(layer == 0 ? vid_target_select_depth_layer(hd_shadows.depth, layer) : vid_target_next_part(layer)))
        {
            vid_cancel();
            return 0;
        }
        vid_viewport((VID_RECT){0, 0, HD_SHADOW_SIZE, HD_SHADOW_SIZE});
        for (uint32 row = 0; row < 3; ++row)
        {
            memcpy(records + layer * 16 + row * 4, draw.view.m[row], sizeof(float) * 3);
            records[layer * 16 + row * 4 + 3] = draw.view.t[row];
        }
        if (!hd_shadow_object(hd_shadows.caster[layer], NULL, &draw, 1))
        {
            vid_cancel();
            return 0;
        }
    }
    if (!vid_end())
        return 0;
    vid_tex_commit(hd_shadows.records);
    hd_shadows.ready = 1;
    return 1;
}

#if USE_NET
sint32 hd_object_screen(const OBJECT *object, const MATRIXF *camera, float fraction, float projection, float width, float height, float *x, float *y)
{
    MATRIXF world, view;
    float screen_x, screen_y;
    if (object == NULL || (object->flags & 2) || !hd_object_world_matrix(object, fraction, &world))
        return 0;
    world.t[1] -= object->extent;
    CompMatrixf(camera, &world, &view);
    if (view.t[2] <= 256 || view.t[2] >= 8388608)
        return 0;
    screen_x = width * 0.5f + projection * view.t[0] / view.t[2];
    screen_y = height * 0.5f + projection * view.t[1] / view.t[2];
    if (screen_x < 0 || screen_x >= width || screen_y < 0 || screen_y >= height)
        return 0;
    *x = screen_x;
    *y = screen_y;
    return 1;
}

static sint32 hd_name_text(HD_UI *ui, const char *name, float origin_x, float origin_y, sint32 width, sint32 height)
{
    const FONT *font = main_font;
    // keep atlas geometry local until the float vertex transform
    sint32 x = 0, y = 0;
    uint32 character;
    GpuDrawPrimitive primitive = {0};
    primitive.count = 4;
    primitive.flags = GPU_DRAW_TEXTURE;
    primitive.page = (font->atlas.page | 32) & 0x9FF;
    primitive.clut = font->atlas.clut;
    primitive.clip[2] = width;
    primitive.clip[3] = height;
    while ((character = (uint8)*name++) != 0)
    {
        uint32 index = character - font->first_character;
        if (index >= font->glyph_count)
            return 0;
        const FONT_GLYPH *glyph = &font->glyphs[index];
        uint16 uv = font->atlas.uv.uv + (glyph->u | (uint32)glyph->v << 8);
        sint32 left = x + glyph->bearing, right = left + glyph->width;
        sint32 bottom = y + font->glyph_height;
        primitive.vertex[0] = (GpuDrawVertex){left, y, (uint8)uv, uv >> 8, 0x808080};
        primitive.vertex[1] = (GpuDrawVertex){right, y, (uint8)uv + glyph->width, uv >> 8, 0x808080};
        primitive.vertex[2] = (GpuDrawVertex){left, bottom, (uint8)uv, (uv >> 8) + font->glyph_height, 0x808080};
        primitive.vertex[3] = (GpuDrawVertex){right, bottom, (uint8)uv + glyph->width, (uv >> 8) + font->glyph_height, 0x808080};
        if (!hd_ui_append_at(ui, &primitive, origin_x, origin_y))
            return 0;
        x += glyph->advance;
    }
    return 1;
}

static sint32 hd_game_nameplates(float fraction, sint32 width, sint32 height)
{
    MATRIXF camera;
    HD_GAME_VIEW *view = &hd_game.view[0];
    float logical_width = width * (240.0f / height);
    uint32 slot;
    if (!online_game_active() || online_game_overlay())
        return 1;
    if (hd_game.labels == NULL)
        hd_game.labels = hd_ui_create();
    if (hd_game.labels == NULL || !hd_camera_view_matrix(view->camera, fraction, &camera))
        return 0;
    hd_ui_clear(hd_game.labels);
    for (slot = 0; slot < NET_SESSION_CAPACITY; ++slot)
    {
        VEHICLE *actor = online_game_actor(slot);
        const char *name = online_game_nameplate(slot);
        float x, y;
        if (!name || !actor || !hd_object_screen(&actor->rigid.object, &camera, fraction, view->projection, logical_width, 240, &x, &y))
            continue;
        float half_width = font_word_width(main_font, name) * 0.5f;
        if (x >= half_width && x + half_width <= logical_width && y >= main_font->glyph_height)
        {
            if (!hd_name_text(hd_game.labels, name, x - half_width, y - main_font->glyph_height, (sint32)ceilf(logical_width), 240))
                return 0;
        }
    }
    return hd_ui_draw(hd_game.labels, hd_game.vram.image, 0, 0, logical_width, 240);
}
#endif

sint32 hd_game_present(float fraction)
{
    sint32 width, height, result;
    uint32 index;
    HD_MODEL_RENDER render = {0};
    if (!hd_game.active || !hd_game.ui_valid || !hd_vram_update(&hd_game.vram))
    {
        return 0;
    }
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
    {
        hd_game.drawable_width = hd_game.drawable_height = 0;
        return 1;
    }
    if (width != hd_game.drawable_width || height != hd_game.drawable_height)
    {
        hd_game.drawable_width = width;
        hd_game.drawable_height = height;
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
    }
    if (hd_pause.active)
        fraction = hd_game.fraction;
    else if (!hd_render_offscreen)
        hd_game.fraction = fraction;
    if (hd_game.scene == NULL)
        hd_game.scene = vid_target_create_masked_surface();
    if (!hd_shadows_capture(fraction) || hd_game.scene == NULL)
        return 0;
    hd_feedback.screen_ready = 0;
    if (!vid_begin(0, 0, 0))
        return 0;
    if (!vid_target_select_offscreen(hd_game.scene))
    {
        vid_cancel();
        return 0;
    }
    ++hd_game.frame;
    render.color = hd_game.color;
    render.textured = hd_game.textured;
    render.vram = hd_game.vram.image;
    render.output_mask = 1;
    render.blended = &hd_game.blended;
    render.depth_test = render.depth_write = render.cull = 1;
    for (index = 0; index < hd_game.views; ++index)
    {
        HD_GAME_VIEW *view = &hd_game.view[index];
        VID_RECT viewport = {0, 0, width, height};
        HD_MODEL_DRAW draw = {0};
        MATRIXF camera, pose, flat, camera_light;
        HD_VIEW_BOUNDS bounds;
        hd_game.current_view = index;
        view->flare_count = 0;
        hd_game.blended.count = 0;
        if (hd_game.split == 1)
        {
            sint32 edge = height / 2;
            viewport.y = index == 0 ? 0 : edge;
            viewport.h = index == 0 ? edge : height - edge;
        }
        else if (hd_game.split == 2)
        {
            sint32 edge = width / 2;
            viewport.x = index == 0 ? 0 : edge;
            viewport.w = index == 0 ? edge : width - edge;
        }
        if (viewport.w <= 0 || viewport.h <= 0)
            continue;
        if (!hd_camera_view_matrix(view->camera, fraction, &camera) || !hd_camera_pose(view->camera, fraction, &pose))
        {
            vid_cancel();
            hd_game_flares_reset(0);
            hd_game_flares_reset(1);
            return 0;
        }
        flat = camera;
        hd_matrix_remove_yaw(&flat);
        MulMatrix0f(&view->light, &pose, &camera_light);
        view->camera_light = camera_light;
        draw.color = view->color;
        draw.shadow_world = pose;
        draw.shadows = hd_shadows.ready;
        draw.focal_y = 2.0f * view->projection / view->logical_height;
        draw.focal_x = draw.focal_y * viewport.h / viewport.w;
        draw.near_z = 256;
        draw.far_z = 8388608;
        draw.fraction = fraction;
        draw.viewport_width = (float)viewport.w;
        draw.viewport_height = (float)viewport.h;
        draw.logical_height = (float)view->logical_height;
        bounds = hd_view_bounds(&camera, &draw);
        draw.atmosphere = hd_world_atmosphere(hd_game.terrain->fog, hd_game.terrain->horizon);
        vid_viewport(viewport);
        view->viewport = viewport;
        sint32 valid = hd_background_draw(view, &pose, &draw) && hd_ground_draw(hd_game.terrain, hd_game.roads, hd_game.vram.image, &camera, &draw, index, &bounds);
        if (!valid || !hd_scene_junctions(&camera, &camera_light, &draw, &render) || !hd_scene_list(&object_active, &camera, &flat, &camera_light, &draw, &render, view) || !hd_scene_tree(object_tree, &bounds, &camera, &flat, &camera_light, &draw, &render, view) || !hd_cables_draw(hd_game.cables, hd_game.color, &camera, &draw) || !hd_scene_sun(&camera, &camera_light, &draw, &render) || !hd_blend_draw(&hd_game.blended))
        {
            vid_cancel();
            hd_game_flares_reset(0);
            hd_game_flares_reset(1);
            return 0;
        }
        if (view->flare_count != 0)
        {
            vid_uniforms(NULL, 0);
            vid_pass(hd_game.mask_material);
            if (!vid_submit(hd_game.background_geometry, NULL, 0, 6))
            {
                vid_cancel();
                return 0;
            }
        }
    }
    if (!vid_end())
    {
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
        return 0;
    }
    for (index = 0; index < hd_game.views; ++index)
    {
        if (!hd_game_flares_resolve(&hd_game.view[index]))
        {
            hd_game_flares_reset(0);
            hd_game_flares_reset(1);
            return 0;
        }
    }
    if (!hd_screen_begin(width, height, 1))
    {
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
        return 0;
    }
    if (hd_game.copy_material == NULL)
        hd_game.copy_material = vid_mat_create();
    if (hd_game.copy_material == NULL)
    {
        vid_cancel();
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
        return 0;
    }
    VID_MATERIAL_DATA *copy = vid_mat_data(hd_game.copy_material);
    copy->shader = hd_shaders[HD_SHADER_COPY];
    copy->texture = vid_target_texture(hd_game.scene);
    vid_mat_commit(hd_game.copy_material);
    vid_viewport((VID_RECT){0, 0, width, height});
    vid_uniforms(NULL, 0);
    vid_pass(hd_game.copy_material);
    if (!vid_submit(hd_game.background_geometry, NULL, 0, 6))
    {
        vid_cancel();
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
        return 0;
    }
    for (index = 0; index < hd_game.views; ++index)
    {
        hd_game.current_view = index;
        vid_viewport(hd_game.view[index].viewport);
        if (!hd_flares_draw(&hd_game.view[index]))
        {
            vid_cancel();
            hd_game_flares_reset(0);
            hd_game_flares_reset(1);
            return 0;
        }
        HD_GAME_VIEW *view = &hd_game.view[index];
        for (uint32 overlay = 0; overlay < 2; ++overlay)
        {
            HD_MODEL_DRAW draw = {0};
            HD_MODEL_RENDER render = {0};
            MODEL *model = overlay ? view->target_model : view->indicator;
            if (overlay)
            {
                if (!view->target || !hd_target_matrix(view, fraction, &draw.view))
                    continue;
            }
            else
            {
                if (!model)
                    continue;
                draw.view = view->indicator_matrix;
            }
            MulMatrix0f(&view->camera_light, &draw.view, &draw.light);
            draw.color = view->color;
            draw.ambient = (VEC3F){0.25f, 0.25f, 0.25f};
            draw.focal_y = 2.0f * view->projection / view->logical_height;
            draw.focal_x = draw.focal_y * view->viewport.h / view->viewport.w;
            draw.viewport_width = (float)view->viewport.w;
            draw.viewport_height = (float)view->viewport.h;
            draw.logical_height = (float)view->logical_height;
            draw.near_z = 256;
            draw.far_z = 8388608;
            draw.fraction = fraction;
            render.color = hd_game.color;
            render.textured = hd_game.textured;
            render.vram = hd_game.vram.image;
            render.depth_test = render.depth_write = render.cull = 1;
            if (!vid_clear_depth() || !hd_model_prepare(model) || !hd_model_render(model, &draw, &render, 0, model->hd->mesh->count))
            {
                vid_cancel();
                hd_game_flares_reset(0);
                hd_game_flares_reset(1);
                return 0;
            }
        }
    }
    vid_viewport((VID_RECT){0, 0, width, height});
#if USE_NET
    if (!hd_game_nameplates(fraction, width, height))
    {
        vid_cancel();
        return 0;
    }
#endif
    {
        float logical_width = height > 0 ? width * (240.0f / height) : 320;
        if (!hd_ui_draw(hd_game.ui, hd_game.vram.image, (logical_width - 320) * 0.5f, 0, logical_width, 240))
        {
            vid_cancel();
            hd_game_flares_reset(0);
            hd_game_flares_reset(1);
            return 0;
        }
    }
    if (!hd_flash_draw())
    {
        vid_cancel();
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
        return 0;
    }
    if (hd_pause.active)
    {
        float logical_width = width * (240.0f / height);
        if (!hd_ui_draw(hd_pause.ui, hd_game.vram.image, (logical_width - 320) * 0.5f, 0, logical_width, 240))
        {
            vid_cancel();
            hd_game_flares_reset(0);
            hd_game_flares_reset(1);
            return 0;
        }
    }
    result = hd_screen_end();
    for (index = 0; index < hd_game.views; ++index)
    {
        hd_flares_finish(hd_game.view[index].flare_visibility, result);
    }
    if (!result)
    {
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
    }
    return result;
}

sint32 hd_game_transition_source(void)
{
    HD_FROZEN_SCENE source = {0};
    sint32 active = hd_game.active, valid;
    hd_transition_clear();
    if (hd_game.views == 0 || !hd_game.ui_valid || hd_pause.active)
        return 0;
    if (!active)
    {
        uint64 frame = hd_game.frame;
        hd_render_offscreen = 1;
        hd_game.active = 1;
        hd_game_flares_reset(0);
        hd_game_flares_reset(1);
        valid = hd_game_present(1) && hd_game.frame != frame;
        if (valid && (hd_game.view[0].flare_count != 0 || (hd_game.views == 2 && hd_game.view[1].flare_count != 0)))
            valid = hd_game_present(1);
        hd_game.active = active;
        hd_render_offscreen = 0;
        if (!valid)
            return 0;
    }
    if (!hd_transition_capture())
        return 0;
    if (!active)
        return 1;
    /* the original transition photo still has one canonical SDK VRAM owner */
    if (hd_exit_scene.views != 0)
        valid = hd_scene_draw(&hd_exit_scene);
    else
    {
        valid = hd_scene_capture(&source, &hd_game.display, &video_state.disp_env[1 - video_state.scene_buffer_idx].disp, hd_game.views, hd_packets.ui, hd_packets.world);
        if (valid)
            valid = hd_scene_draw(&source);
    }
    hd_scene_free(&source);
    hd_scene_free(&hd_exit_scene);
    return valid;
}

static void hd_pause_release(void)
{
    hd_scene_free(&hd_pause.scene);
    gpu_render_list_free(hd_pause.menu);
    hd_pause.menu = NULL;
}

sint32 hd_pause_begin(void)
{
    if (hd_pause.active || hd_game.views == 0 || !hd_game.ui_valid)
        return 0;
    if (hd_pause.ui == NULL)
        hd_pause.ui = hd_ui_create();
    hd_pause.menu = gpu_render_list_create();
    if (hd_pause.ui == NULL || hd_pause.menu == NULL || !hd_scene_capture(&hd_pause.scene, &hd_game.display, &video_state.disp_env[1 - video_state.scene_buffer_idx].disp, hd_game.views, hd_packets.ui, hd_packets.world))
    {
        hd_pause_release();
        return 0;
    }
    hd_ui_clear(hd_pause.ui);
    hd_pause.active = 1;
    return 1;
}

sint32 hd_pause_mode(void)
{
    sint32 active = xport_hd != 0;
    if (!hd_pause.active || active == hd_game.active)
        return 0;
    hd_game.active = active;
    gpu_set_raster(!active);
    hd_game_flares_reset(0);
    hd_game_flares_reset(1);
    return 1;
}

sint32 hd_pause_ui_begin(DRAWENV *environment)
{
    if (!hd_pause.active || environment == NULL)
        return 0;
    gpu_frame_begin();
    gpu_set_raster(0);
    PutDrawEnv(environment);
    gpu_set_raster(1);
    if (!gpu_render_list_suspend(hd_pause.menu))
    {
        gpu_set_raster(!hd_game.active);
        gpu_frame_end();
        return 0;
    }
    hd_ui_clear(hd_pause.ui);
    gpu_set_draw_observer(hd_game_ui_observe, hd_pause.ui);
    return 1;
}

sint32 hd_pause_ui_end(void)
{
    sint32 valid = gpu_render_list_end(hd_pause.menu);
    gpu_set_draw_observer(NULL, NULL);
    gpu_set_raster(!hd_game.active);
    gpu_frame_end();
    return valid;
}

sint32 hd_pause_present(void)
{
    sint32 valid;
    if (!hd_pause.active)
        return 0;
    if (hd_game.active)
        return hd_game_present(hd_game.fraction);
    gpu_frame_begin();
    valid = hd_scene_draw(&hd_pause.scene) && gpu_render_list_replay(hd_pause.menu);
    gpu_frame_end();
    return valid && gpu_present();
}

sint32 hd_pause_transition_source(void)
{
    if (!hd_pause.active || hd_pause.scene.views == 0)
        return 0;
    hd_scene_free(&hd_exit_scene);
    hd_exit_scene = hd_pause.scene;
    memset(&hd_pause.scene, 0, sizeof(hd_pause.scene));
    return 1;
}

void hd_pause_end(void)
{
    hd_pause.active = 0;
    gpu_set_draw_observer(NULL, NULL);
    if (hd_pause.scene.views != 0)
    {
        /* retain source commands until the next completed gameplay frame */
        hd_scene_free(&hd_exit_scene);
        hd_exit_scene = hd_pause.scene;
        memset(&hd_pause.scene, 0, sizeof(hd_pause.scene));
    }
    hd_pause_release();
    hd_ui_clear(hd_pause.ui);
    hd_packets_clear();
    hd_game_flares_reset(0);
    hd_game_flares_reset(1);
    if (!hd_game.active)
    {
        if (!hd_og_begin(&hd_game.display))
            XASSERT(0);
    }
}

void hd_game_end(void)
{
    hd_feedback.screen_ready = 0;
    if (hd_pause.active)
        hd_pause_end();
    hd_scene_free(&hd_exit_scene);
    hd_og.pending = 0;
    hd_game_ui_end();
    hd_packets_clear();
    hd_game.active = 0;
    hd_game.views = 0;
    hd_game.blended.count = 0;
    hd_shadows.ready = 0;
    hd_shadows.count = 0;
    for (uint32 layer = 0; layer < HD_SHADOW_CARS; ++layer)
    {
        hd_shadows.caster[layer] = NULL;
    }
    hd_game_flares_reset(0);
    hd_game_flares_reset(1);
    hd_terrain_free(hd_game.terrain);
    hd_game.terrain = NULL;
    hd_roads_free(hd_game.roads);
    hd_game.roads = NULL;
    hd_cables_free(hd_game.cables);
    hd_game.cables = NULL;
    for (uint32 index = 0; index < 2; ++index)
    {
        HD_GAME_VIEW *view = &hd_game.view[index];
        hd_flares_free(view->flare_visibility);
        vid_tex_free(view->flare_parameters);
    }
    memset(hd_game.view, 0, sizeof(hd_game.view));
    gpu_set_raster(1);
}

static void hd_menu_observe(void *context, const GpuDrawPrimitive *primitive)
{
    HD_UI *ui = context != NULL ? context : hd_menu.ui;
    if (primitive != NULL && !hd_ui_append(ui, primitive))
        hd_menu.ui_valid = 0;
}

void hd_menu_end(void)
{
    uint32 layer;
    hd_feedback.screen_ready = 0;
    for (layer = 0; layer < 16; ++layer)
    {
        hd_bitmap_free(hd_menu.layers[layer].image);
    }
    for (layer = 0; layer < 8; ++layer)
    {
        hd_ui_free(hd_menu.previews[layer].overlay);
        gpu_render_list_free(hd_menu.previews[layer].overlay_commands);
    }
    gpu_set_draw_observer(NULL, NULL);
    gpu_render_list_free(hd_menu.commands);
    hd_ui_free(hd_menu.ui);
    hd_bitmap_free(hd_menu.background);
    memset(&hd_menu, 0, sizeof(hd_menu));
    gpu_set_raster(xport_hd == 0);
}

sint32 hd_menu_begin(const void *asset, uint32 bytes)
{
    if (hd_menu.started || !hd_common_prepare())
        return 0;
    hd_menu.background = asset != NULL ? hd_bitmap_decode(asset, bytes, 640, 480, 0) : NULL;
    hd_menu.ui = hd_ui_create();
    hd_menu.commands = gpu_render_list_create();
    if ((asset != NULL && hd_menu.background == NULL) || (asset == NULL && bytes != 0) || hd_menu.ui == NULL || hd_menu.commands == NULL)
    {
        hd_menu_end();
        return 0;
    }
    hd_menu.started = 1;
    hd_menu.active = xport_hd != 0;
    gpu_set_raster(!hd_menu.active);
    return 1;
}

sint32 hd_menu_mode(void)
{
    sint32 active = xport_hd != 0;
    if (active == hd_menu.active)
        return 0;
    hd_menu.active = active;
    gpu_set_raster(!active);
    return 1;
}

sint32 hd_menu_active(void)
{
    return hd_menu.active;
}

sint32 hd_menu_ui_begin(void)
{
    DRAWENV environment;
    if (!hd_menu.started)
        return 0;
    gpu_frame_begin();
    SetDefDrawEnv(&environment, 0, 0, 640, 480);
    environment.dfe = 1;
    environment.tpage = GetTPage(0, 1, 0, 0);
    gpu_set_raster(0);
    PutDrawEnvNative(&environment);
    gpu_set_raster(1);
    if (!gpu_render_list_suspend(hd_menu.commands))
    {
        gpu_set_raster(!hd_menu.active);
        gpu_frame_end();
        return 0;
    }
    hd_ui_clear(hd_menu.ui);
    hd_menu.ui_valid = 1;
    gpu_set_draw_observer(hd_menu_observe, NULL);
    return 1;
}

sint32 hd_menu_ui_end(void)
{
    sint32 valid = gpu_render_list_end(hd_menu.commands);
    gpu_set_draw_observer(NULL, NULL);
    gpu_set_raster(!hd_menu.active);
    gpu_frame_end();
    hd_menu.valid = valid && hd_menu.ui_valid;
    return hd_menu.valid;
}

sint32 hd_menu_preview(uint32 index, OBJECT *object, const PSX_RECT *rectangle, sint32 center_x, sint32 center_y)
{
    MATRIXF light, pose;
    if (!hd_menu.started || index >= 8 || rectangle == NULL || rectangle->w <= 0 || rectangle->h <= 0)
        return 0;
    if (!hd_menu.order_valid)
    {
        uint32 slot;
        for (slot = 0; slot < 8; ++slot)
        {
            hd_menu.order[slot] = slot;
        }
        hd_menu.order_valid = 1;
    }
    hd_menu.previews[index].object = object;
    hd_menu.previews[index].native_surface = (PSX_RECT){0};
    hd_menu.previews[index].rectangle = *rectangle;
    hd_menu.previews[index].center_x = center_x;
    hd_menu.previews[index].center_y = center_y;
    hd_menu.previews[index].camera = hd_matrix_float(&camera_view.view);
    light = hd_matrix_float(&lighting.world);
    pose = hd_matrix_float(&camera_view.pose);
    MulMatrix0f(&light, &pose, &hd_menu.previews[index].camera_light);
    hd_menu.previews[index].color = hd_matrix_float(&lighting.color);
    hd_menu.previews[index].projection = camera_view.proj;
    hd_menu.previews[index].source_camera = camera_view;
    hd_menu.previews[index].source_lighting = lighting;
    return 1;
}

sint32 hd_menu_preview_nodes(uint32 index, uint32 ambient)
{
    if (!hd_menu.started || index >= 8 || ambient > 255)
        return 0;
    hd_menu.previews[index].node_tree = 1;
    hd_menu.previews[index].ambient = ambient;
    return 1;
}

sint32 hd_menu_preview_surface(uint32 index, const PSX_RECT *surface)
{
    if (!hd_menu.started || index >= 8 || surface == NULL || surface->x < 0 || surface->y < 0 || surface->w <= 0 || surface->h <= 0 || surface->x + surface->w > 1024 || surface->y + surface->h > 512 || surface->w != hd_menu.previews[index].rectangle.w || surface->h != hd_menu.previews[index].rectangle.h || hd_menu.previews[index].overlay_commands != NULL)
        return 0;
    hd_menu.previews[index].native_surface = *surface;
    return 1;
}

void hd_menu_preview_background(uint32 index, sint32 clear, uint32 color)
{
    XASSERT(index < 8);
    if (index >= 8)
        return;
    hd_menu.previews[index].clear = clear != 0;
    hd_menu.previews[index].background = color;
}

static sint32 hd_menu_preview_order(uint32 index, uint32 anchor, sint32 after)
{
    uint32 source = 0, target = 0, slot;
    if (!hd_menu.started || !hd_menu.order_valid || index >= 8 || anchor >= 8 || index == anchor)
        return 0;
    for (slot = 0; slot < 8; ++slot)
    {
        if (hd_menu.order[slot] == index)
            source = slot;
    }
    memmove(&hd_menu.order[source], &hd_menu.order[source + 1], (7 - source) * sizeof(uint32));
    for (slot = 0; slot < 7; ++slot)
    {
        if (hd_menu.order[slot] == anchor)
            target = slot + (after != 0);
    }
    memmove(&hd_menu.order[target + 1], &hd_menu.order[target], (7 - target) * sizeof(uint32));
    hd_menu.order[target] = index;
    hd_menu.previews[index].layered = 1;
    return 1;
}

sint32 hd_menu_preview_layer(uint32 index, uint32 after)
{
    return hd_menu_preview_order(index, after, 1);
}

sint32 hd_menu_preview_underlay(uint32 index, uint32 before)
{
    return hd_menu_preview_order(index, before, 0);
}

sint32 hd_menu_overlay_begin(uint32 index)
{
    DRAWENV environment;
    const PSX_RECT *rectangle;
    if (!hd_menu.started || index >= 8)
        return 0;
    rectangle = &hd_menu.previews[index].rectangle;
    if (rectangle->w <= 0 || rectangle->h <= 0 || hd_menu.previews[index].native_surface.w > 0)
        return 0;
    if (hd_menu.previews[index].overlay == NULL)
        hd_menu.previews[index].overlay = hd_ui_create();
    if (hd_menu.previews[index].overlay_commands == NULL)
        hd_menu.previews[index].overlay_commands = gpu_render_list_create();
    if (hd_menu.previews[index].overlay == NULL || hd_menu.previews[index].overlay_commands == NULL)
        return 0;
    gpu_frame_begin();
    gpu_set_raster(0);
    SetDefDrawEnv(&environment, rectangle->x, rectangle->y, rectangle->w, rectangle->h);
    environment.dfe = 1;
    PutDrawEnvNative(&environment);
    gpu_set_raster(1);
    if (!gpu_render_list_suspend(hd_menu.previews[index].overlay_commands))
    {
        gpu_set_raster(!hd_menu.active);
        gpu_frame_end();
        return 0;
    }
    hd_ui_clear(hd_menu.previews[index].overlay);
    hd_menu.ui_valid = 1;
    hd_menu.previews[index].overlay_valid = 0;
    gpu_set_draw_observer(hd_menu_observe, hd_menu.previews[index].overlay);
    return 1;
}

sint32 hd_menu_overlay_end(uint32 index)
{
    sint32 valid;
    if (index >= 8 || hd_menu.previews[index].overlay_commands == NULL)
        return 0;
    valid = gpu_render_list_end(hd_menu.previews[index].overlay_commands) && hd_menu.ui_valid;
    gpu_set_draw_observer(NULL, NULL);
    gpu_set_raster(!hd_menu.active);
    gpu_frame_end();
    hd_menu.previews[index].overlay_valid = valid;
    return valid;
}

void hd_menu_cursor(OBJECT *cursor, const PSX_RECT *rectangle)
{
    if (!hd_menu_preview(0, cursor, rectangle, rectangle->w / 2, rectangle->h / 2))
        XASSERT(0);
}

sint32 hd_menu_layer(uint32 index, const void *asset, uint32 bytes, const PSX_RECT *rectangle)
{
    HD_BITMAP *image = NULL;
    if (!hd_menu.started || index >= 16 || (asset != NULL && (rectangle == NULL || rectangle->w <= 0 || rectangle->h <= 0)))
        return 0;
    if (asset != NULL)
    {
        image = hd_bitmap_decode(asset, bytes, rectangle->w, rectangle->h, 0);
        if (image == NULL)
            return 0;
    }
    hd_bitmap_free(hd_menu.layers[index].image);
    hd_menu.layers[index].image = image;
    if (image != NULL)
        hd_menu.layers[index].rectangle = *rectangle;
    return 1;
}

sint32 hd_menu_video(uint32 index, const uint8 *rgb, uint32 bytes, const PSX_RECT *rectangle)
{
    HD_BITMAP *image, *created = NULL;
    uint16 *pixels;
    uint32 pixel, count;
    if (!hd_menu.started || index >= 16 || rgb == NULL || rectangle == NULL || rectangle->w <= 0 || rectangle->h <= 0 || (size_t)rectangle->w * rectangle->h * 3 > bytes)
        return 0;
    image = hd_menu.layers[index].image;
    if (image == NULL || image->width != rectangle->w || image->height != rectangle->h)
    {
        image = created = hd_bitmap_create(rectangle->w, rectangle->h);
        if (image == NULL)
            return 0;
    }
    pixels = (uint16 *)vid_tex_data(image->pixels);
    if (pixels == NULL)
    {
        hd_bitmap_free(created);
        return 0;
    }
    count = image->width * image->height;
    for (pixel = 0; pixel < count; ++pixel)
    {
        uint32 r = ((uint32)rgb[pixel * 3] + 4) >> 3;
        uint32 g = ((uint32)rgb[pixel * 3 + 1] + 4) >> 3;
        uint32 b = ((uint32)rgb[pixel * 3 + 2] + 4) >> 3;
        uint16 word = (uint16)((r > 31 ? 31 : r) | (g > 31 ? 31 : g) << 5 | (b > 31 ? 31 : b) << 10);
        image->native[pixel] = word;
        pixels[pixel] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | 1);
    }
    vid_tex_commit(image->pixels);
    if (created != NULL)
    {
        hd_bitmap_free(hd_menu.layers[index].image);
        hd_menu.layers[index].image = created;
    }
    hd_menu.layers[index].rectangle = *rectangle;
    return 1;
}

static sint32 hd_menu_native_previews(void)
{
    DRAWENV environment;
    PSX_RECT rectangle, target;
    CAMERA_VIEW saved_camera = camera_view;
    LIGHTING_STATE saved_lighting = lighting;
    uint32 index;
    sint32 valid = 1;
    video_swap_buffer();
    for (index = 0; index < 8; ++index)
    {
        if (hd_menu.previews[index].object == NULL && hd_menu.previews[index].overlay_commands == NULL && !hd_menu.previews[index].clear)
            continue;
        rectangle = hd_menu.previews[index].rectangle;
        target = hd_menu.previews[index].native_surface.w > 0 ? hd_menu.previews[index].native_surface : rectangle;
        SetDefDrawEnv(&environment, target.x, target.y, target.w, target.h);
        environment.ofs[0] = environment.ofs[1] = 0;
        environment.dfe = 1;
        environment.isbg = hd_menu.previews[index].clear;
        environment.r0 = hd_menu.previews[index].background;
        environment.g0 = hd_menu.previews[index].background >> 8;
        environment.b0 = hd_menu.previews[index].background >> 16;
        environment.tpage = GetTPage(0, 1, 0, 0);
        PutDrawEnvNative(&environment);
        geometry_set_offset(target.x + hd_menu.previews[index].center_x, target.y + hd_menu.previews[index].center_y);
        geometry_set_proj(hd_menu.previews[index].projection);
        camera_view = hd_menu.previews[index].source_camera;
        lighting = hd_menu.previews[index].source_lighting;
        if (hd_menu.previews[index].object != NULL)
        {
            if (hd_menu.previews[index].node_tree)
            {
                uint32 ambient = hd_menu.previews[index].ambient;
                SetBackColor(ambient, ambient, ambient);
                render_node_tree(hd_menu.previews[index].object, &camera_view.view);
            }
            else
                render_object(hd_menu.previews[index].object);
        }
        if (hd_menu.previews[index].overlay_commands == NULL && index + 1 < 8 && memcmp(&hd_menu.previews[index].native_surface, &hd_menu.previews[index + 1].native_surface, sizeof(target)) == 0 && !hd_menu.previews[index + 1].clear && hd_menu.previews[index + 1].object != NULL && memcmp(&hd_menu.previews[index].rectangle, &hd_menu.previews[index + 1].rectangle, sizeof(rectangle)) == 0 && hd_menu.previews[index].center_x == hd_menu.previews[index + 1].center_x && hd_menu.previews[index].center_y == hd_menu.previews[index + 1].center_y && memcmp(&hd_menu.previews[index].source_camera, &hd_menu.previews[index + 1].source_camera, sizeof(camera_view)) == 0 && memcmp(&hd_menu.previews[index].source_lighting, &hd_menu.previews[index + 1].source_lighting, sizeof(lighting)) == 0)
            continue;
        DrawOTag(video_state.ordering + 4095);
        DrawSync(0);
        if (hd_menu.previews[index].native_surface.w > 0 && gpu_get_raster() && MoveImage(&target, rectangle.x, rectangle.y) != 0)
        {
            valid = 0;
            break;
        }
        if (hd_menu.previews[index].overlay_commands != NULL && (!hd_menu.previews[index].overlay_valid || !gpu_render_list_replay(hd_menu.previews[index].overlay_commands)))
        {
            valid = 0;
            break;
        }
        video_select_buffer(video_state.ot_buffer_idx);
    }
    camera_view = saved_camera;
    lighting = saved_lighting;
    return valid;
}

static sint32 hd_menu_prepare_object(OBJECT *object)
{
    OBJECT *child;
    if (object->model != NULL && !hd_model_prepare(object->model))
        return 0;
    if (object->lod_model != NULL && !hd_model_prepare(object->lod_model))
        return 0;
    if ((object->flags & 8) != 0 && object->slot.ground != NULL && !hd_model_prepare(object->slot.ground->model))
        return 0;
    for (child = object->child; child != NULL; child = child->next)
    {
        if (!hd_menu_prepare_object(child))
            return 0;
    }
    return 1;
}

sint32 hd_menu_prepare_native(void)
{
    sint32 raster, valid = 1;
    uint32 index;
    if (!hd_menu.started)
        return 0;
    raster = gpu_get_raster();
    gpu_frame_begin();
    gpu_set_raster(0);
    valid = hd_menu_native_previews();
    for (index = 0; index < 8 && valid; ++index)
    {
        if (hd_menu.previews[index].object != NULL)
            valid = hd_menu_prepare_object(hd_menu.previews[index].object);
    }
    gpu_set_raster(raster);
    gpu_frame_end();
    return valid;
}

sint32 hd_menu_og_frame(void)
{
    PSX_RECT rectangle = {0, 0, 640, 480};
    uint32 index;
    sint32 valid = 1;
    if (!hd_menu.started || !hd_menu.valid || hd_menu.active)
        return 0;
    gpu_frame_begin();
    if (hd_menu.background != NULL)
        valid = hd_bitmap_upload(hd_menu.background, &rectangle);
    else
    {
        video_setup_bitmap_draw();
        video_draw_solid_rect(&rectangle, 0);
    }
    for (index = 0; index < 16 && valid; ++index)
    {
        if (hd_menu.layers[index].image != NULL)
            valid = hd_bitmap_upload(hd_menu.layers[index].image, &hd_menu.layers[index].rectangle);
    }
    if (valid)
        valid = gpu_render_list_replay(hd_menu.commands);
    if (valid)
        valid = hd_menu_native_previews();
    gpu_frame_end();
    return valid;
}

sint32 hd_menu_present(float fraction)
{
    sint32 width, height;
    VID_RECT viewport, preview;
    uint32 index, pass;
    HD_MODEL_RENDER render = {0};
    HD_MODEL_DRAW draw = {0};
    MATRIXF flat;
    PSX_RECT destination = {0, 0, 640, 480};
    if (!hd_menu.started || !hd_menu.valid)
        return 0;
    if (!hd_menu.active)
        return gpu_present();
    if (!hd_vram_update(&hd_game.vram))
        return 0;
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
        return 1;
    viewport = (VID_RECT){0, 0, width, height};
    if ((sint64)width * 3 > (sint64)height * 4)
    {
        viewport.w = height * 4 / 3;
        viewport.x = (width - viewport.w) / 2;
    }
    else
    {
        viewport.h = width * 3 / 4;
        viewport.y = (height - viewport.h) / 2;
    }
    if (!hd_screen_begin(width, height, 0))
        return 0;
    vid_viewport(viewport);
    if (hd_menu.background != NULL && !hd_bitmap_draw(hd_menu.background, &destination, 0, 0, 640, 480))
        goto fail;
    for (index = 0; index < 16; ++index)
    {
        if (hd_menu.layers[index].image != NULL && !hd_bitmap_draw(hd_menu.layers[index].image, &hd_menu.layers[index].rectangle, 0, 0, 640, 480))
            goto fail;
    }
    if (!hd_ui_draw(hd_menu.ui, hd_game.vram.image, 0, 0, 640, 480))
        goto fail;
    for (index = 0; index < 8; ++index)
    {
        if (hd_menu.previews[index].clear)
        {
            const PSX_RECT *rectangle = &hd_menu.previews[index].rectangle;
            uint32 color = hd_menu.previews[index].background;
            preview.x = viewport.x + rectangle->x * viewport.w / 640;
            preview.y = viewport.y + rectangle->y * viewport.h / 480;
            preview.w = viewport.x + (rectangle->x + rectangle->w) * viewport.w / 640 - preview.x;
            preview.h = viewport.y + (rectangle->y + rectangle->h) * viewport.h / 480 - preview.y;
            if (preview.w <= 0 || preview.h <= 0)
                continue;
            vid_viewport(preview);
            if (!vid_clear_viewport((color & 255) / 255.0f, (color >> 8 & 255) / 255.0f, (color >> 16 & 255) / 255.0f, 0) || !vid_clear_depth())
                goto fail;
        }
    }
    for (pass = 0; pass < 8; ++pass)
    {
        const PSX_RECT *rectangle;
        index = hd_menu.order[pass];
        rectangle = &hd_menu.previews[index].rectangle;
        if (hd_menu.previews[index].object == NULL && hd_menu.previews[index].overlay == NULL && !hd_menu.previews[index].clear)
            continue;
        preview.x = viewport.x + rectangle->x * viewport.w / 640;
        preview.y = viewport.y + rectangle->y * viewport.h / 480;
        preview.w = viewport.x + (rectangle->x + rectangle->w) * viewport.w / 640 - preview.x;
        preview.h = viewport.y + (rectangle->y + rectangle->h) * viewport.h / 480 - preview.y;
        if (preview.w <= 0 || preview.h <= 0)
            continue;
        vid_viewport(preview);
        draw.color = hd_menu.previews[index].color;
        draw.focal_y = 2.0f * hd_menu.previews[index].projection / rectangle->h;
        draw.focal_x = draw.focal_y * preview.h / preview.w;
        draw.center_x = 2.0f * hd_menu.previews[index].center_x / rectangle->w - 1;
        draw.center_y = 1 - 2.0f * hd_menu.previews[index].center_y / rectangle->h;
        draw.near_z = 256;
        draw.far_z = 8388608;
        draw.fraction = fraction;
        draw.viewport_width = (float)preview.w;
        draw.viewport_height = (float)preview.h;
        draw.logical_height = (float)rectangle->h;
        render.color = hd_game.color;
        render.textured = hd_game.textured;
        render.vram = hd_game.vram.image;
        render.depth_test = render.depth_write = !hd_menu.previews[index].layered;
        render.cull = 1;
        flat = hd_menu.previews[index].camera;
        hd_matrix_remove_yaw(&flat);
        if (hd_menu.previews[index].node_tree)
        {
            float ambient = hd_menu.previews[index].ambient / 256.0f;
            draw.ambient = (VEC3F){ambient, ambient, ambient};
        }
        if (hd_menu.previews[index].object != NULL && !hd_scene_object(hd_menu.previews[index].object, &hd_menu.previews[index].camera, &flat, &hd_menu.previews[index].camera_light, &draw, &render, NULL, !hd_menu.previews[index].node_tree))
            goto fail;
        if (hd_menu.previews[index].overlay != NULL)
        {
            vid_viewport(viewport);
            if (!hd_menu.previews[index].overlay_valid || !hd_ui_draw(hd_menu.previews[index].overlay, hd_game.vram.image, 0, 0, 640, 480))
                goto fail;
        }
    }
    return hd_screen_end();
fail:
    XASSERT(0 && "Shell scene submission failed");
    vid_cancel();
    return 0;
}

sint32 hd_menu_transition_source(void)
{
    sint32 active = hd_menu.active, valid;
    GpuRasterState raster;
    if (!hd_menu.started || !hd_menu.valid)
        return 0;
    if (!active)
    {
        hd_render_offscreen = 1;
        hd_menu.active = 1;
        valid = hd_menu_present(1);
        hd_menu.active = active;
        hd_render_offscreen = 0;
        if (!valid)
            return 0;
    }
    if (!hd_transition_capture())
        return 0;
    if (!active)
        return 1;
    gpu_export_raster(&raster);
    gpu_frame_begin();
    hd_menu.active = 0;
    gpu_set_raster(1);
    valid = hd_menu_og_frame();
    hd_menu.active = active;
    if (!gpu_restore_raster(&raster))
        valid = 0;
    gpu_set_raster(!active);
    gpu_frame_end();
    return valid;
}

void hd_clock_reset(HD_CLOCK *clock, uint64 field, uint32 fields_per_step)
{
    XASSERT(fields_per_step > 0 && fields_per_step <= 120);
    clock->processed = field;
    clock->fields_per_step = fields_per_step;
}

uint32 hd_clock_due(HD_CLOCK *clock, uint64 field, sint32 *discontinuity)
{
    uint64 pending;
    XASSERT(clock->fields_per_step > 0);
    *discontinuity = 0;
    if (field < clock->processed)
    {
        clock->processed = field;
        *discontinuity = 1;
        return 0;
    }
    pending = field - clock->processed;
    if (pending > 120)
    {
        /* discard whole overdue steps while retaining the original phase */
        uint64 excess = pending - 120;
        uint64 discarded = excess / clock->fields_per_step + (excess % clock->fields_per_step != 0);
        clock->processed += discarded * clock->fields_per_step;
        pending = field - clock->processed;
        *discontinuity = 1;
    }
    pending /= clock->fields_per_step;
    return pending > 4 ? 4 : (uint32)pending;
}

void hd_clock_step(HD_CLOCK *clock)
{
    clock->processed += clock->fields_per_step;
}

float hd_clock_phase(const HD_CLOCK *clock, uint64 field, float fraction)
{
    float phase;
    if (field < clock->processed)
    {
        return 0;
    }
    if (field - clock->processed >= clock->fields_per_step)
    {
        return 1;
    }
    phase = ((float)(field - clock->processed) + fraction) / (float)clock->fields_per_step;
    return phase < 0 ? 0 : phase > 1 ? 1 : phase;
}

void hd_loading_end(void)
{
    uint32 layer;
    if (hd_loading.collecting)
    {
        gpu_set_draw_observer(NULL, NULL);
        gpu_frame_end();
    }
    for (layer = 0; layer < 5; ++layer)
    {
        hd_ui_free(hd_loading.ui[layer]);
        gpu_render_list_free(hd_loading.commands[layer]);
        vid_tex_free(hd_loading.textures[layer]);
    }
    hd_bitmap_free(hd_loading.badge);
    hd_bitmap_free(hd_loading.image);
    memset(&hd_loading, 0, sizeof(hd_loading));
}

sint32 hd_loading_begin(const TIM_IMAGE *badge)
{
    uint32 pixel, count;
    uint16 *pixels;
    if (hd_loading.started || badge == NULL || badge->flags != 2 || badge->bitmap_rect.w <= 0 || badge->bitmap_rect.h <= 0 || (size_t)badge->bitmap_rect.w * badge->bitmap_rect.h * 2 > badge->bitmap_bytes)
        return 0;
    hd_loading.badge = hd_bitmap_create(badge->bitmap_rect.w, badge->bitmap_rect.h);
    if (hd_loading.badge == NULL)
        return 0;
    hd_loading.badge_rect = badge->bitmap_rect;
    count = (uint32)badge->bitmap_rect.w * badge->bitmap_rect.h;
    memcpy(hd_loading.badge->native, badge->bitmap_pix, count * sizeof(uint16));
    pixels = (uint16 *)vid_tex_data(hd_loading.badge->pixels);
    if (pixels == NULL)
    {
        hd_loading_end();
        return 0;
    }
    for (pixel = 0; pixel < count; ++pixel)
    {
        uint32 word = hd_loading.badge->native[pixel];
        pixels[pixel] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | 1);
    }
    vid_tex_commit(hd_loading.badge->pixels);
    hd_loading.started = hd_loading.valid = hd_loading.dirty = 1;
    hd_loading.active = xport_hd != 0;
    gpu_set_raster(!hd_loading.active);
    return 1;
}

sint32 hd_loading_image(const void *asset, uint32 bytes)
{
    uint16 dimensions[2];
    HD_BITMAP *image;
    if (!hd_loading.started || hd_loading.collecting || asset == NULL || bytes < 16)
        return 0;
    memcpy(dimensions, asset, sizeof(dimensions));
    if (dimensions[0] != 320 || dimensions[1] != 112)
        return 0;
    image = hd_bitmap_decode((const uint8 *)asset + 4, bytes - 4, dimensions[0], dimensions[1], 0);
    if (image == NULL)
        return 0;
    hd_bitmap_free(hd_loading.image);
    hd_loading.image = image;
    hd_loading.image_rect = (PSX_RECT){0, 10, (sint16)dimensions[0], (sint16)dimensions[1]};
    hd_loading.dirty = 1;
    return 1;
}

static void hd_loading_observe(void *context, const GpuDrawPrimitive *primitive)
{
    if (primitive == NULL || !hd_ui_append(hd_loading.ui[hd_loading.layer], primitive))
        hd_loading.valid = 0;
}

sint32 hd_loading_ui_begin(uint32 layer)
{
    DRAWENV environment;
    if (!hd_loading.started || hd_loading.collecting || layer >= 5)
        return 0;
    if (hd_loading.ui[layer] == NULL)
        hd_loading.ui[layer] = hd_ui_create();
    if (hd_loading.commands[layer] == NULL)
        hd_loading.commands[layer] = gpu_render_list_create();
    if (hd_loading.ui[layer] == NULL || hd_loading.commands[layer] == NULL)
        return 0;
    gpu_frame_begin();
    SetDefDrawEnv(&environment, 0, 0, 320, 240);
    environment.dfe = 1;
    PutDrawEnvNative(&environment);
    if (!gpu_render_list_begin(hd_loading.commands[layer], &environment))
    {
        gpu_frame_end();
        return 0;
    }
    hd_ui_clear(hd_loading.ui[layer]);
    vid_tex_free(hd_loading.textures[layer]);
    hd_loading.textures[layer] = NULL;
    hd_loading.layer = layer;
    hd_loading.collecting = 1;
    gpu_set_draw_observer(hd_loading_observe, NULL);
    return 1;
}

static sint32 hd_loading_font_source(const TEXTURE *texture)
{
    PSX_RECT rectangles[2];
    uint32 region, x, y, layer = hd_loading.layer;
    uint16 *pixels;
    tex_rects(texture, &rectangles[0], &rectangles[1]);
    hd_loading.textures[layer] = vid_tex_create_fmt(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT, VID_RGBA5551);
    if (hd_loading.textures[layer] == NULL)
        return 0;
    pixels = (uint16 *)vid_tex_data(hd_loading.textures[layer]);
    if (pixels == NULL)
        return 0;
    memset(pixels, 0, GPU_VRAM_WIDTH * GPU_VRAM_HEIGHT * sizeof(uint16));
    for (region = 0; region < ((texture->page >> 7 & 3) < 2 ? 2u : 1u); ++region)
    {
        const PSX_RECT *rectangle = &rectangles[region];
        /* only font atlas and palette words are retained, never framebuffer pixels
     */
        if (rectangle->x < 0 || rectangle->y < 0 || (rectangle->x < 320 && rectangle->y < 480) || rectangle->w <= 0 || rectangle->h <= 0 || rectangle->x + rectangle->w > GPU_VRAM_WIDTH || rectangle->y + rectangle->h > GPU_VRAM_HEIGHT)
            return 0;
        for (y = (uint32)rectangle->y; y < (uint32)(rectangle->y + rectangle->h); ++y)
        {
            for (x = (uint32)rectangle->x; x < (uint32)(rectangle->x + rectangle->w); ++x)
            {
                uint32 word = VRAM[y * GPU_VRAM_WIDTH + x];
                pixels[y * GPU_VRAM_WIDTH + x] = (uint16)((word & 31) << 11 | (word & 992) << 1 | (word & 31744) >> 9 | word >> 15);
            }
        }
        for (y = (uint32)rectangle->y & ~(GPU_RENDER_TEXTURE_BLOCK - 1); y < (uint32)(rectangle->y + rectangle->h); y += GPU_RENDER_TEXTURE_BLOCK)
        {
            for (x = (uint32)rectangle->x & ~(GPU_RENDER_TEXTURE_BLOCK - 1); x < (uint32)(rectangle->x + rectangle->w); x += GPU_RENDER_TEXTURE_BLOCK)
            {
                if (!gpu_render_list_preserve_texture(hd_loading.commands[layer], x, y))
                    return 0;
            }
        }
    }
    vid_tex_commit(hd_loading.textures[layer]);
    return 1;
}

sint32 hd_loading_ui_end(const TEXTURE *texture)
{
    sint32 valid;
    if (!hd_loading.collecting)
        return 0;
    valid = gpu_render_list_end(hd_loading.commands[hd_loading.layer]);
    gpu_set_draw_observer(NULL, NULL);
    hd_loading.collecting = 0;
    if (valid && texture != NULL)
        valid = hd_loading_font_source(texture);
    gpu_frame_end();
    hd_loading.valid &= valid;
    hd_loading.dirty = 1;
    return hd_loading.valid;
}

sint32 hd_loading_present(void)
{
    uint32 layer;
    sint32 width, height, valid = 1;
    VID_RECT viewport;
    PSX_RECT rectangle = {0, 0, 320, 240};
    if (!hd_loading.started || !hd_loading.valid || hd_loading.collecting)
        return 0;
    if (hd_loading.active != (xport_hd != 0))
    {
        hd_loading.active = xport_hd != 0;
        hd_loading.dirty = 1;
    }
    gpu_set_raster(!hd_loading.active);
    if (!hd_loading.active)
    {
        if (hd_loading.dirty)
        {
            DRAWENV environment;
            gpu_frame_begin();
            SetDefDrawEnv(&environment, 0, 0, 320, 240);
            PutDrawEnvNative(&environment);
            video_draw_solid_rect(&rectangle, 0);
            valid = hd_bitmap_upload(hd_loading.badge, &hd_loading.badge_rect);
            for (layer = 0; layer < 5 && valid; ++layer)
            {
                if (layer == 1 && hd_loading.image != NULL)
                    valid = hd_bitmap_upload(hd_loading.image, &hd_loading.image_rect);
                if (valid && hd_loading.commands[layer] != NULL)
                    valid = gpu_render_list_replay(hd_loading.commands[layer]);
            }
            gpu_frame_end();
            hd_loading.dirty = 0;
        }
        return valid && gpu_present();
    }
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0)
        return 1;
    viewport = (VID_RECT){0, 0, width, height};
    if ((sint64)width * 3 > (sint64)height * 4)
    {
        viewport.w = height * 4 / 3;
        viewport.x = (width - viewport.w) / 2;
    }
    else
    {
        viewport.h = width * 3 / 4;
        viewport.y = (height - viewport.h) / 2;
    }
    if (!hd_screen_begin(width, height, 0))
        return 0;
    vid_viewport(viewport);
    valid = hd_bitmap_draw(hd_loading.badge, &hd_loading.badge_rect, 0, 0, 320, 240);
    for (layer = 0; layer < 5 && valid; ++layer)
    {
        if (layer == 1 && hd_loading.image != NULL)
            valid = hd_bitmap_draw(hd_loading.image, &hd_loading.image_rect, 0, 0, 320, 240);
        if (valid && hd_loading.ui[layer] != NULL)
            valid = hd_ui_draw(hd_loading.ui[layer], hd_loading.textures[layer], 0, 0, 320, 240);
    }
    if (!valid)
    {
        vid_cancel();
        return 0;
    }
    return hd_screen_end();
}
