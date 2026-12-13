#ifndef R_SDLGPU_H
#define R_SDLGPU_H

#include "quakedef.h"

#ifdef DP_SDL3

typedef enum sdlgpu_shader_e
{
	SDLGPU_SHADER_GENERIC = 0,
	SDLGPU_SHADER_SURFACE = 1,
	SDLGPU_SHADER_DEPTH   = 2,
	SDLGPU_SHADER_COUNT   = 3
} sdlgpu_shader_t;

#define SDLGPU_MAX_DLIGHTS 16
#define SDLGPU_MAX_SHADOWS 16

typedef struct sdlgpu_surface_params_s
{
	float color_ambient[4];   // rgb = ambient, a = alpha
	float color_diffuse[4];   // rgb = diffuse, a = alphakill threshold (0 or 0.5)
	float color_glow[4];      // rgb = glow, a = has_glow
	float color_pants[4];     // rgb = pants, a = has_pants
	float color_shirt[4];     // rgb = shirt, a = has_shirt
	float light_dir_mode[4];  // xyz = dir, w = mode (0=lightmap, 1=lightdir, 2=flat, 3=vertexcolor, 4=lightsource)
	float light_color[4];     // rgb = lightcolor, a = has_diffuse_tex
	float fog_color[4];       // rgb = fogcolor, a = has_fog
	float eye_pos[4];
	float fog_params[4];      // x = fograngerecip, y = has_fog
	float spec_params[4];     // x = specular_scale, y = specular_power, z = has_normal, w = has_gloss
	float deluxe_params[4];   // x = has_deluxe, y = deluxe_modelspace, z = glow_hdr_boost, w = write_depth_alpha
	float texmatrix[16];
	float modelmatrix[16];
	int tex_color;
	int tex_lightmap;
	int tex_glow;
	int tex_pants;
	int tex_shirt;
	int tex_normal;
	int tex_gloss;
	int tex_deluxe;
} sdlgpu_surface_params_t;

extern cvar_t vid_sdlgpu;
extern cvar_t vid_sdlgpu_hidpi;
extern cvar_t r_sdlgpu_msaa;
extern cvar_t r_sdlgpu_bloom;
extern cvar_t r_sdlgpu_bloom_intensity;
extern cvar_t r_sdlgpu_bloom_threshold;
extern cvar_t r_sdlgpu_tonemap;
extern cvar_t r_sdlgpu_dlights;
extern cvar_t r_sdlgpu_ssao;
extern cvar_t r_sdlgpu_ssao_intensity;
extern cvar_t r_sdlgpu_ssao_radius;
extern cvar_t r_sdlgpu_ssao_scale;
extern cvar_t r_sdlgpu_sharpen;
extern cvar_t r_sdlgpu_water;
extern cvar_t r_sdlgpu_shadows;
extern cvar_t r_sdlgpu_relief;
extern cvar_t r_sdlgpu_relief_scale;
extern cvar_t r_sdlgpu_dlight_shadows;

void SDLGPU_RegisterCvars(void);

// Dynamic point lights & ground contact shadows (called once per 3D frame from R_RenderScene)
void SDLGPU_SetDynamicLights(int count, const float *pos_radius4f, const float *color4f);
void SDLGPU_SetShadowCasters(int count, const float *pos_radius4f);

// Device & swapchain lifecycle (called from vid_sdl.c)
qboolean SDLGPU_Init(void *sdl_window, int width, int height, qboolean vsync);
void SDLGPU_Shutdown(void);
void SDLGPU_Resize(int width, int height);
void SDLGPU_SetVSync(qboolean vsync);
const char *SDLGPU_GetDriverName(void);

// Frame lifecycle (called from gl_backend.c / vid_sdl.c / gl_rmain.c)
void SDLGPU_BeginFrame(void);
void SDLGPU_End3DScene(void);
void SDLGPU_EndFrameAndPresent(void);
void SDLGPU_Flush(void);
void SDLGPU_ReadPixelsBGRA(int x, int y, int width, int height, unsigned char *outpixels);

// State setters (called from gl_backend.c)
void SDLGPU_SetViewport(int x, int y, int width, int height, float znear, float zfar);
void SDLGPU_SetScissor(int x, int y, int width, int height);
void SDLGPU_SetScissorTest(qboolean enable);
void SDLGPU_SetBlendFunc(int src, int dst);
void SDLGPU_SetBlendSubtract(qboolean subtract);
void SDLGPU_SetDepthMask(qboolean write);
void SDLGPU_SetDepthTest(qboolean enable);
void SDLGPU_SetDepthFunc(int glfunc);
void SDLGPU_SetDepthRange(float znear, float zfar);
void SDLGPU_SetCullFace(int glcull);
void SDLGPU_SetColorMask(int r, int g, int b, int a);
void SDLGPU_SetPolygonOffset(float factor, float units);
void SDLGPU_SetAlphaTest(qboolean enable);
void SDLGPU_SetColor(float r, float g, float b, float a);
void SDLGPU_Clear(int mask, const float *colorvalue, float depthvalue, int stencilvalue);

// Shader & uniform setup (called from gl_rmain.c)
void SDLGPU_SetupGeneric(int tex0, qboolean suppress_tex_alpha, float alpha_mul);
void SDLGPU_SetupSurface(const sdlgpu_surface_params_t *params);
void SDLGPU_SetupDepth(void);

// Geometry draw (called from R_Mesh_Draw in gl_backend.c)
void SDLGPU_Draw(
	int firstvertex, int numvertices, int numtriangles,
	const int *element3i, void *element3i_vb, size_t element3i_offset,
	const unsigned short *element3s, void *element3s_vb, size_t element3s_offset,
	const void *vertex_ptr, size_t vertex_stride, void *vertex_vb, size_t vertex_vb_offset,
	const void *color_ptr, size_t color_stride, int color_components, int color_gltype, void *color_vb, size_t color_vb_offset,
	const void *normal_ptr, size_t normal_stride, void *normal_vb, size_t normal_vb_offset,
	const void *uv0_ptr, size_t uv0_stride, void *uv0_vb, size_t uv0_vb_offset,
	const void *uv1_ptr, size_t uv1_stride, void *uv1_vb, size_t uv1_vb_offset,
	const float *mvp16f
);

// Static GPU buffer management (called from R_Mesh_*MeshBuffer in gl_backend.c)
void *SDLGPU_CreateBuffer(const void *data, size_t size, qboolean isindexbuffer);
void SDLGPU_UpdateBuffer(void *buf, const void *data, size_t size, size_t offset);
void SDLGPU_DestroyBuffer(void *buf);

// Texture management (called from gl_textures.c)
int SDLGPU_CreateTexture2D(int width, int height, int miplevels, textype_t textype, int flags);
void SDLGPU_UploadTexture2DMip(int texnum, int mip, int x, int y, int width, int height, const void *data, size_t datasize, textype_t textype);
void SDLGPU_DestroyTexture(int texnum);

#endif // DP_SDL3
#endif // R_SDLGPU_H
