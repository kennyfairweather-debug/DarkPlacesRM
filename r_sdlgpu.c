#include "quakedef.h"

#ifdef DP_SDL3
#include <SDL3/SDL.h>
#include "r_sdlgpu.h"
#include "r_sdlgpu_shaders.h"
#if defined(__aarch64__)
#include <arm_neon.h>
#define SDLGPU_USE_NEON 1
#endif

cvar_t vid_sdlgpu = {CVAR_SAVE, "vid_sdlgpu", "1", "use SDL3 SDL_GPU native renderer (Metal/Vulkan/D3D12) instead of OpenGL"};
cvar_t vid_sdlgpu_hidpi = {CVAR_SAVE, "vid_sdlgpu_hidpi", "1", "enable Retina / HiDPI native pixel density for SDL_GPU window"};
cvar_t r_sdlgpu_msaa = {CVAR_SAVE, "r_sdlgpu_msaa", "4", "hardware MSAA sample count for SDL_GPU 3D rendering (1, 2, or 4)"};
cvar_t r_sdlgpu_bloom = {CVAR_SAVE, "r_sdlgpu_bloom", "1", "enable native HDR bloom post-processing in SDL_GPU"};
cvar_t r_sdlgpu_bloom_intensity = {CVAR_SAVE, "r_sdlgpu_bloom_intensity", "0.35", "bloom intensity multiplier in SDL_GPU"};
cvar_t r_sdlgpu_bloom_threshold = {CVAR_SAVE, "r_sdlgpu_bloom_threshold", "0.85", "HDR luminance threshold for bloom in SDL_GPU"};
cvar_t r_sdlgpu_tonemap = {CVAR_SAVE, "r_sdlgpu_tonemap", "1", "enable PBR Neutral filmic tonemapping for HDR 3D rendering in SDL_GPU"};
cvar_t r_sdlgpu_dlights = {CVAR_SAVE, "r_sdlgpu_dlights", "1", "enable single-pass dynamic point lights (rockets, plasma, explosions) in SDL_GPU"};
cvar_t r_sdlgpu_ssao = {CVAR_SAVE, "r_sdlgpu_ssao", "1", "enable depth-based Screen-Space Ambient Occlusion in SDL_GPU"};
cvar_t r_sdlgpu_ssao_intensity = {CVAR_SAVE, "r_sdlgpu_ssao_intensity", "0.45", "SSAO contact shadow intensity in SDL_GPU"};
cvar_t r_sdlgpu_ssao_radius = {CVAR_SAVE, "r_sdlgpu_ssao_radius", "0.4", "SSAO sampling radius scale in SDL_GPU"};
cvar_t r_sdlgpu_ssao_scale = {CVAR_SAVE, "r_sdlgpu_ssao_scale", "0", "SSAO downscale divisor (0 = auto: 4 at >=4MP / 2 below, 2 = half-res, 4 = quarter-res)"};
cvar_t r_sdlgpu_sharpen = {CVAR_SAVE, "r_sdlgpu_sharpen", "0.35", "AMD FidelityFX CAS contrast-adaptive sharpening strength in SDL_GPU (0..1)"};
cvar_t r_sdlgpu_water = {CVAR_SAVE, "r_sdlgpu_water", "1", "enable animated procedural Fresnel water ripples & specular glints in SDL_GPU"};
cvar_t r_sdlgpu_shadows = {CVAR_SAVE, "r_sdlgpu_shadows", "1", "enable real-time ground contact shadows under players, flags & items in SDL_GPU"};
cvar_t r_sdlgpu_relief = {CVAR_SAVE, "r_sdlgpu_relief", "1", "enable 4-step parallax relief mapping using normal-map alpha height in SDL_GPU"};
cvar_t r_sdlgpu_relief_scale = {CVAR_SAVE, "r_sdlgpu_relief_scale", "0.035", "parallax relief depth scale in SDL_GPU"};
cvar_t r_sdlgpu_dlight_shadows = {CVAR_SAVE, "r_sdlgpu_dlight_shadows", "1", "enable real-time 6-face cubemap shadows for primary dynamic light in SDL_GPU"};
cvar_t r_sdlgpu_softparticles = {CVAR_SAVE, "r_sdlgpu_softparticles", "1", "enable depth-faded soft particles (smoke, explosions, plasma) in SDL_GPU"};
cvar_t r_sdlgpu_softparticles_scale = {CVAR_SAVE, "r_sdlgpu_softparticles_scale", "24.0", "depth fade distance in Quake units for SDL_GPU soft particles"};
cvar_t r_sdlgpu_ssr = {CVAR_SAVE, "r_sdlgpu_ssr", "1", "enable real-time screen-space water reflections in SDL_GPU"};
cvar_t r_sdlgpu_ssr_intensity = {CVAR_SAVE, "r_sdlgpu_ssr_intensity", "0.65", "screen-space water reflection blend strength in SDL_GPU (0..1)"};
cvar_t vid_sdlgpu_presentmode = {CVAR_SAVE, "vid_sdlgpu_presentmode", "0", "SDL_GPU swapchain present mode: 0=auto (follows vid_vsync), 1=VSync (FIFO), 2=Mailbox (low-latency tear-free), 3=Immediate (uncapped)"};
cvar_t vid_sdlgpu_maxframes = {CVAR_SAVE, "vid_sdlgpu_maxframes", "0", "SDL_GPU allowed frames in flight: 0=auto (1 for low-latency VSync, 3 for uncapped), 1..3=override"};
cvar_t r_sdlgpu_profile = {0, "r_sdlgpu_profile", "0", "print per-second SDL_GPU frame timing breakdown to console"};

static void SDLGPU_PresetUltra_f(void)
{
	Cvar_SetValueQuick(&r_sdlgpu_msaa, 4);
	Cvar_SetValueQuick(&r_sdlgpu_bloom, 1);
	Cvar_SetValueQuick(&r_sdlgpu_bloom_intensity, 0.35f);
	Cvar_SetValueQuick(&r_sdlgpu_tonemap, 1);
	Cvar_SetValueQuick(&r_sdlgpu_dlights, 1);
	Cvar_SetValueQuick(&r_sdlgpu_dlight_shadows, 1);
	Cvar_SetValueQuick(&r_sdlgpu_ssao, 1);
	Cvar_SetValueQuick(&r_sdlgpu_ssao_intensity, 0.45f);
	Cvar_SetValueQuick(&r_sdlgpu_ssao_scale, 0);
	Cvar_SetValueQuick(&r_sdlgpu_sharpen, 0.35f);
	Cvar_SetValueQuick(&r_sdlgpu_water, 1);
	Cvar_SetValueQuick(&r_sdlgpu_ssr, 1);
	Cvar_SetValueQuick(&r_sdlgpu_softparticles, 1);
	Cvar_SetValueQuick(&r_sdlgpu_shadows, 1);
	Cvar_SetValueQuick(&r_sdlgpu_relief, 1);
	Con_Printf("SDL_GPU preset: ULTRA (4x MSAA, HDR Bloom, SSAO, Relief, Dynamic Light Shadows, Water SSR, Soft Particles, Ground Shadows, CAS)\n");
}

static void SDLGPU_PresetCompetitive_f(void)
{
	Cvar_SetValueQuick(&r_sdlgpu_msaa, 2);
	Cvar_SetValueQuick(&r_sdlgpu_bloom, 0);
	Cvar_SetValueQuick(&r_sdlgpu_tonemap, 1);
	Cvar_SetValueQuick(&r_sdlgpu_dlights, 1);
	Cvar_SetValueQuick(&r_sdlgpu_dlight_shadows, 0);
	Cvar_SetValueQuick(&r_sdlgpu_ssao, 0);
	Cvar_SetValueQuick(&r_sdlgpu_sharpen, 0.35f);
	Cvar_SetValueQuick(&r_sdlgpu_water, 1);
	Cvar_SetValueQuick(&r_sdlgpu_ssr, 0);
	Cvar_SetValueQuick(&r_sdlgpu_softparticles, 1);
	Cvar_SetValueQuick(&r_sdlgpu_shadows, 1);
	Cvar_SetValueQuick(&r_sdlgpu_relief, 0);
	Con_Printf("SDL_GPU preset: COMPETITIVE (2x MSAA, CAS, Dynamic Lights, Soft Particles, Ground Shadows — max FPS & clarity)\n");
}

void SDLGPU_RegisterCvars(void)
{
	Cvar_RegisterVariable(&vid_sdlgpu);
	Cvar_RegisterVariable(&vid_sdlgpu_hidpi);
	Cvar_RegisterVariable(&vid_sdlgpu_presentmode);
	Cvar_RegisterVariable(&vid_sdlgpu_maxframes);
	Cvar_RegisterVariable(&r_sdlgpu_msaa);
	Cvar_RegisterVariable(&r_sdlgpu_bloom);
	Cvar_RegisterVariable(&r_sdlgpu_bloom_intensity);
	Cvar_RegisterVariable(&r_sdlgpu_bloom_threshold);
	Cvar_RegisterVariable(&r_sdlgpu_tonemap);
	Cvar_RegisterVariable(&r_sdlgpu_dlights);
	Cvar_RegisterVariable(&r_sdlgpu_dlight_shadows);
	Cvar_RegisterVariable(&r_sdlgpu_ssao);
	Cvar_RegisterVariable(&r_sdlgpu_ssao_intensity);
	Cvar_RegisterVariable(&r_sdlgpu_ssao_radius);
	Cvar_RegisterVariable(&r_sdlgpu_ssao_scale);
	Cvar_RegisterVariable(&r_sdlgpu_sharpen);
	Cvar_RegisterVariable(&r_sdlgpu_water);
	Cvar_RegisterVariable(&r_sdlgpu_ssr);
	Cvar_RegisterVariable(&r_sdlgpu_ssr_intensity);
	Cvar_RegisterVariable(&r_sdlgpu_softparticles);
	Cvar_RegisterVariable(&r_sdlgpu_softparticles_scale);
	Cvar_RegisterVariable(&r_sdlgpu_shadows);
	Cvar_RegisterVariable(&r_sdlgpu_relief);
	Cvar_RegisterVariable(&r_sdlgpu_relief_scale);
	Cvar_RegisterVariable(&r_sdlgpu_profile);
	Cmd_AddCommand("r_sdlgpu_preset_ultra", SDLGPU_PresetUltra_f, "apply high-fidelity Metal graphics preset");
	Cmd_AddCommand("r_sdlgpu_preset_competitive", SDLGPU_PresetCompetitive_f, "apply high-FPS competitive Metal graphics preset");
}

#define MAX_SDLGPU_TEXTURES    8192
#define MAX_SDLGPU_SAMPLERS    16
#define MAX_SDLGPU_PSOS        512
#define SDLGPU_PSO_HASH_SIZE   1024
#define SDLGPU_VBUF_SIZE       (16 * 1024 * 1024)
#define SDLGPU_IBUF_SIZE       (4 * 1024 * 1024)
#define SDLGPU_UPLOAD_BUF_SIZE (16 * 1024 * 1024)
#define MAX_SDLGPU_TEX_UPLOADS 1024
#define MAX_SDLGPU_BUF_UPLOADS 1024

typedef struct sdlgpu_tex_upload_s
{
	SDL_GPUTexture *texture;
	Uint32 src_offset;
	Uint32 mip;
	Uint32 x, y, w, h;
} sdlgpu_tex_upload_t;

typedef struct sdlgpu_buf_upload_s
{
	SDL_GPUBuffer *buffer;
	Uint32 src_offset;
	Uint32 dst_offset;
	Uint32 size;
} sdlgpu_buf_upload_t;

typedef struct sdlgpu_vertex_s
{
	float pos[3];
	float normal[3];
	float color[4];
	float uv0[2];
	float uv1[2];
} sdlgpu_vertex_t; // 56 bytes

typedef struct sdlgpu_generic_vert_u_s
{
	float mvp[16];
	float texmatrix[16];
} sdlgpu_generic_vert_u_t;

typedef struct sdlgpu_generic_frag_u_s
{
	float color_tint[4];
	float params[4];      // x: has_tex0, y: suppress_tex_alpha, z: alpha_kill, w: alpha_mul
	float soft_params[4]; // x: soft_depth_range, y: inv_w, z: inv_h, w: additive_rgb_fade
} sdlgpu_generic_frag_u_t;

typedef struct sdlgpu_surface_vert_u_s
{
	float mvp[16];
	float texmatrix[16];
	float model_matrix[16];
	float eye_pos[4];
	float fog_params[4];
} sdlgpu_surface_vert_u_t;

typedef struct sdlgpu_dlight_u_s
{
	float meta[4]; // x = num_lights, yzw = camera world pos
	float pos_radius[SDLGPU_MAX_DLIGHTS][4];
	float color[SDLGPU_MAX_DLIGHTS][4];
	float shadow_meta[4]; // x = num_shadows
	float shadows[SDLGPU_MAX_SHADOWS][4]; // xyz = foot pos, w = radius
} sdlgpu_dlight_u_t;

typedef struct sdlgpu_surface_frag_u_s
{
	float color_ambient[4];
	float color_diffuse[4];
	float color_glow[4];
	float color_pants[4];
	float color_shirt[4];
	float light_dir_mode[4];
	float light_color[4];
	float fog_color[4];
	float spec_params[4];
	float deluxe_params[4];
	float ssr_params[4];
} sdlgpu_surface_frag_u_t;

typedef struct sdlgpu_depth_vert_u_s
{
	float mvp[16];
} sdlgpu_depth_vert_u_t;

typedef struct sdlgpu_texslot_s
{
	qboolean used;
	SDL_GPUTexture *texture;
	SDL_GPUTextureFormat format;
	int width;
	int height;
	int miplevels;
	int flags;
	int sampler_idx;
} sdlgpu_texslot_t;

typedef struct sdlgpu_pso_key_s
{
	Uint8 shader;
	Uint8 blend_enable;
	Uint8 blend_src;
	Uint8 blend_dst;
	Uint8 blend_subtract;
	Uint8 depth_test;
	Uint8 depth_write;
	Uint8 depth_func;
	Uint8 cull_mode;
	Uint8 color_mask;
	Uint8 poly_offset;
	Uint8 stream_layout; // 0 = interleaved dynamic, 0x10|mask = 5-stream static VBOs
	Uint8 target_mode;   // 0 = swapchain (1x), 1 = HDR 16f (MSAA)
} sdlgpu_pso_key_t;

typedef struct sdlgpu_pso_entry_s
{
	sdlgpu_pso_key_t key;
	SDL_GPUGraphicsPipeline *pipeline;
} sdlgpu_pso_entry_t;

typedef enum sdlgpu_cmd_type_e
{
	SDLGPU_CMD_CLEAR       = 0,
	SDLGPU_CMD_DRAW        = 1,
	SDLGPU_CMD_POSTPROCESS = 2
} sdlgpu_cmd_type_t;

typedef struct sdlgpu_cmd_s
{
	sdlgpu_cmd_type_t type;
	// Clear data
	int clear_mask;
	float clear_color[4];
	float clear_depth;
	int clear_stencil;
	// Draw state
	sdlgpu_pso_key_t pso_key;
	int vp_x, vp_y, vp_w, vp_h;
	float vp_znear, vp_zfar;
	qboolean scissor_enable;
	int sc_x, sc_y, sc_w, sc_h;
	// Geometry
	Sint32 vertex_offset;
	Uint32 first_index;
	Uint32 num_indices;
	qboolean use_index32;
	SDL_GPUBuffer *static_vbs[5];
	Uint32 static_vb_offsets[5];
	SDL_GPUBuffer *static_ib;
	Uint32 static_ib_offset;
	// Textures (slot indices into sdlgpu_textures)
	int tex_slots[8];
	// Uniform payloads
	union {
		struct {
			sdlgpu_generic_vert_u_t v;
			sdlgpu_generic_frag_u_t f;
		} generic;
		struct {
			sdlgpu_surface_vert_u_t v;
			sdlgpu_surface_frag_u_t f;
		} surface;
		struct {
			sdlgpu_depth_vert_u_t v;
		} depth;
	} u;
} sdlgpu_cmd_t;

typedef struct sdlgpu_state_s
{
	qboolean initialized;
	SDL_Window *window;
	SDL_GPUDevice *device;
	SDL_GPUTextureFormat swapchain_format;
	SDL_GPUTextureFormat depth_format;
	SDL_GPUTextureFormat hdr_format;
	SDL_GPUTexture *depth_texture;
	Uint32 depth_width;
	Uint32 depth_height;

	// 3D HDR + MSAA + Bloom offscreen targets
	SDL_GPUTexture *hdr_msaa_tex;
	SDL_GPUTexture *hdr_resolve_tex;
	SDL_GPUTexture *scene_snap_tex;
	SDL_GPUTexture *hdr_depth_tex;
	SDL_GPUTexture *bloom_tex[2];
	SDL_GPUTexture *ssao_tex[2];
	int last_presentmode;
	int last_maxframes;
	Uint32 hdr_width;
	Uint32 hdr_height;
	Uint32 bloom_width;
	Uint32 bloom_height;
	Uint32 ssao_width;
	Uint32 ssao_height;
	Uint32 ssao_alloc_div;
	SDL_GPUSampleCount hdr_alloc_samples;

	// Post-process shaders & pipelines
	SDL_GPUShader *post_vert_shader;
	SDL_GPUShader *post_bright_frag;
	SDL_GPUShader *post_blur_frag;
	SDL_GPUShader *post_ssao_frag;
	SDL_GPUShader *post_ssao_blur_frag;
	SDL_GPUShader *post_composite_frag;
	SDL_GPUGraphicsPipeline *pso_bloom_bright;
	SDL_GPUGraphicsPipeline *pso_bloom_blur;
	SDL_GPUGraphicsPipeline *pso_ssao;
	SDL_GPUGraphicsPipeline *pso_ssao_blur;
	SDL_GPUGraphicsPipeline *pso_composite;

	// Real-time 6-face cubemap shadow map for primary dynamic light
	SDL_GPUTexture *shadow_cube;
	SDL_GPUShader *shadow_vert_shader;
	SDL_GPUShader *shadow_frag_shader;
	SDL_GPUGraphicsPipeline *pso_shadow_dyn;
	SDL_GPUGraphicsPipeline *pso_shadow_static;

	// Per-frame dynamic point lights (forward+ single pass)
	sdlgpu_dlight_u_t dlights;
	int window_width;
	int window_height;
	qboolean vsync;

	// Shaders
	SDL_GPUShader *vert_shaders[SDLGPU_SHADER_COUNT];
	SDL_GPUShader *frag_shaders[SDLGPU_SHADER_COUNT];

	// Samplers: bit0=linear, bit1=clamp, bit2=mipmap
	SDL_GPUSampler *samplers[MAX_SDLGPU_SAMPLERS];

	// Default 1x1 white fallback texture
	int white_texnum;

	// Textures (1-based indexing so 0 means unbound)
	sdlgpu_texslot_t textures[MAX_SDLGPU_TEXTURES];

	// PSO cache (linear array + open-addressed O(1) hash table)
	sdlgpu_pso_entry_t psos[MAX_SDLGPU_PSOS];
	int pso_hash[SDLGPU_PSO_HASH_SIZE];
	int num_psos;

	// Batched texture & static buffer upload staging
	SDL_GPUTransferBuffer *upload_transfer;
	unsigned char *upload_map;
	Uint32 upload_used;
	sdlgpu_tex_upload_t tex_uploads[MAX_SDLGPU_TEX_UPLOADS];
	int num_tex_uploads;
	sdlgpu_buf_upload_t buf_uploads[MAX_SDLGPU_BUF_UPLOADS];
	int num_buf_uploads;

	// Frame dynamic buffers
	SDL_GPUBuffer *vbuf;
	SDL_GPUBuffer *ibuf;
	SDL_GPUBuffer *default_attr_buf;
	SDL_GPUTransferBuffer *vtransfer;
	SDL_GPUTransferBuffer *itransfer;
	unsigned char *vmap;
	unsigned char *imap;
	Uint32 vbuf_verts_used;
	Uint32 vbuf_used;
	Uint32 ibuf_used;
	Uint32 vbuf_uploaded;
	Uint32 ibuf_uploaded;

	// Recorded frame commands
	sdlgpu_cmd_t *cmds;
	int num_cmds;
	int max_cmds;
	qboolean frame_presented;

	// Current GL-like state shadow
	int vp_x, vp_y, vp_w, vp_h;
	float vp_znear, vp_zfar;
	qboolean scissor_enable;
	int sc_x, sc_y, sc_w, sc_h;
	int blend_src;
	int blend_dst;
	qboolean blend_subtract;
	qboolean depth_write;
	qboolean depth_test;
	int depth_func;
	int cull_face;
	int color_mask;
	qboolean poly_offset_enable;
	qboolean alpha_test;
	float color4f[4];

	// Current shader & material state
	sdlgpu_shader_t current_shader;
	int generic_tex0;
	qboolean generic_suppress_alpha;
	float generic_alpha_mul;
	sdlgpu_surface_params_t surface_params;
} sdlgpu_state_t;

static sdlgpu_state_t gpu;

static const float sdlgpu_identity16f[16] = {
	1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 1, 0,
	0, 0, 0, 1
};

static SDL_GPUBlendFactor SDLGPU_MapBlendFactor(int glfactor)
{
	switch (glfactor)
	{
	case GL_ZERO:                return SDL_GPU_BLENDFACTOR_ZERO;
	case GL_ONE:                 return SDL_GPU_BLENDFACTOR_ONE;
	case GL_SRC_COLOR:           return SDL_GPU_BLENDFACTOR_SRC_COLOR;
	case GL_ONE_MINUS_SRC_COLOR: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
	case GL_DST_COLOR:           return SDL_GPU_BLENDFACTOR_DST_COLOR;
	case GL_ONE_MINUS_DST_COLOR: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR;
	case GL_SRC_ALPHA:           return SDL_GPU_BLENDFACTOR_SRC_ALPHA;
	case GL_ONE_MINUS_SRC_ALPHA: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
	case GL_DST_ALPHA:           return SDL_GPU_BLENDFACTOR_DST_ALPHA;
	case GL_ONE_MINUS_DST_ALPHA: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
	default:                     return SDL_GPU_BLENDFACTOR_ONE;
	}
}

static SDL_GPUCompareOp SDLGPU_MapCompareOp(int glfunc)
{
	switch (glfunc)
	{
	case GL_NEVER:    return SDL_GPU_COMPAREOP_NEVER;
	case GL_LESS:     return SDL_GPU_COMPAREOP_LESS;
	case GL_EQUAL:    return SDL_GPU_COMPAREOP_EQUAL;
	case GL_LEQUAL:   return SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
	case GL_GREATER:  return SDL_GPU_COMPAREOP_GREATER;
	case GL_NOTEQUAL: return SDL_GPU_COMPAREOP_NOT_EQUAL;
	case GL_GEQUAL:   return SDL_GPU_COMPAREOP_GREATER_OR_EQUAL;
	case GL_ALWAYS:   return SDL_GPU_COMPAREOP_ALWAYS;
	default:          return SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
	}
}

static SDL_GPUCullMode SDLGPU_MapCullMode(int glcull)
{
	switch (glcull)
	{
	case GL_FRONT: return SDL_GPU_CULLMODE_FRONT;
	case GL_BACK:  return SDL_GPU_CULLMODE_BACK;
	default:       return SDL_GPU_CULLMODE_NONE;
	}
}

static Uint8 SDLGPU_EncodeBlend(int glfactor)
{
	return (Uint8)SDLGPU_MapBlendFactor(glfactor);
}

static Uint8 SDLGPU_EncodeCompare(int glfunc)
{
	return (Uint8)SDLGPU_MapCompareOp(glfunc);
}

static Uint8 SDLGPU_EncodeCull(int glcull)
{
	return (Uint8)SDLGPU_MapCullMode(glcull);
}

static SDL_GPUShader *SDLGPU_CompileMSL(const char *source, SDL_GPUShaderStage stage, Uint32 num_samplers, Uint32 num_uniform_buffers)
{
	SDL_GPUShaderCreateInfo info;
	SDL_GPUShader *shader;

	memset(&info, 0, sizeof(info));
	info.code = (const Uint8 *)source;
	info.code_size = strlen(source) + 1;
	info.entrypoint = "main0";
	info.format = SDL_GPU_SHADERFORMAT_MSL;
	info.stage = stage;
	info.num_samplers = num_samplers;
	info.num_uniform_buffers = num_uniform_buffers;

	shader = SDL_CreateGPUShader(gpu.device, &info);
	if (!shader)
		Con_Printf("SDLGPU_CompileMSL failed: %s\n", SDL_GetError());
	return shader;
}

static qboolean SDLGPU_EnsureDepthTexture(Uint32 w, Uint32 h)
{
	SDL_GPUTextureCreateInfo dinfo;

	if (w == 0 || h == 0)
		return false;
	if (gpu.depth_texture && gpu.depth_width == w && gpu.depth_height == h)
		return true;

	if (gpu.depth_texture)
	{
		SDL_ReleaseGPUTexture(gpu.device, gpu.depth_texture);
		gpu.depth_texture = NULL;
	}

	memset(&dinfo, 0, sizeof(dinfo));
	dinfo.type = SDL_GPU_TEXTURETYPE_2D;
	dinfo.format = gpu.depth_format;
	dinfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
	dinfo.width = w;
	dinfo.height = h;
	dinfo.layer_count_or_depth = 1;
	dinfo.num_levels = 1;
	dinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;

	gpu.depth_texture = SDL_CreateGPUTexture(gpu.device, &dinfo);
	if (!gpu.depth_texture)
	{
		Con_Printf("SDLGPU: Failed to create depth texture %ux%u: %s\n", w, h, SDL_GetError());
		return false;
	}
	gpu.depth_width = w;
	gpu.depth_height = h;
	return true;
}

static Uint32 SDLGPU_HashPSOKey(const sdlgpu_pso_key_t *key)
{
	const Uint8 *p = (const Uint8 *)key;
	Uint32 h = 2166136261u;
	size_t i;
	for (i = 0; i < sizeof(*key); i++)
	{
		h ^= (Uint32)p[i];
		h *= 16777619u;
	}
	return h & (SDLGPU_PSO_HASH_SIZE - 1);
}

static void SDLGPU_RebuildPSOHash(void)
{
	int i;
	for (i = 0; i < SDLGPU_PSO_HASH_SIZE; i++)
		gpu.pso_hash[i] = -1;
	for (i = 0; i < gpu.num_psos; i++)
	{
		Uint32 slot = SDLGPU_HashPSOKey(&gpu.psos[i].key);
		while (gpu.pso_hash[slot] != -1)
			slot = (slot + 1) & (SDLGPU_PSO_HASH_SIZE - 1);
		gpu.pso_hash[slot] = i;
	}
}

static SDL_GPUGraphicsPipeline *SDLGPU_GetOrCreatePSO(const sdlgpu_pso_key_t *key)
{
	Uint32 slot;
	SDL_GPUGraphicsPipelineCreateInfo pinfo;
	SDL_GPUVertexBufferDescription vbdescs[5];
	SDL_GPUVertexAttribute vattrs[5];
	SDL_GPUColorTargetDescription cdesc;
	SDL_GPUGraphicsPipeline *pipeline;

	slot = SDLGPU_HashPSOKey(key);
	while (gpu.pso_hash[slot] != -1)
	{
		int idx = gpu.pso_hash[slot];
		if (memcmp(&gpu.psos[idx].key, key, sizeof(*key)) == 0)
			return gpu.psos[idx].pipeline;
		slot = (slot + 1) & (SDLGPU_PSO_HASH_SIZE - 1);
	}

	memset(&pinfo, 0, sizeof(pinfo));
	pinfo.vertex_shader = gpu.vert_shaders[key->shader];
	pinfo.fragment_shader = gpu.frag_shaders[key->shader];
	pinfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

	memset(vbdescs, 0, sizeof(vbdescs));
	memset(vattrs, 0, sizeof(vattrs));

	if (key->stream_layout == 0)
	{
		vbdescs[0].slot = 0;
		vbdescs[0].pitch = sizeof(sdlgpu_vertex_t);
		vbdescs[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
		vbdescs[0].instance_step_rate = 0;

		vattrs[0].location = 0; vattrs[0].buffer_slot = 0; vattrs[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; vattrs[0].offset = (Uint32)offsetof(sdlgpu_vertex_t, pos);
		vattrs[1].location = 1; vattrs[1].buffer_slot = 0; vattrs[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; vattrs[1].offset = (Uint32)offsetof(sdlgpu_vertex_t, normal);
		vattrs[2].location = 2; vattrs[2].buffer_slot = 0; vattrs[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4; vattrs[2].offset = (Uint32)offsetof(sdlgpu_vertex_t, color);
		vattrs[3].location = 3; vattrs[3].buffer_slot = 0; vattrs[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2; vattrs[3].offset = (Uint32)offsetof(sdlgpu_vertex_t, uv0);
		vattrs[4].location = 4; vattrs[4].buffer_slot = 0; vattrs[4].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2; vattrs[4].offset = (Uint32)offsetof(sdlgpu_vertex_t, uv1);

		pinfo.vertex_input_state.vertex_buffer_descriptions = vbdescs;
		pinfo.vertex_input_state.num_vertex_buffers = 1;
	}
	else
	{
		Uint8 mask = key->stream_layout & 0x0F;
		vbdescs[0].slot = 0; vbdescs[0].pitch = 12; vbdescs[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
		vbdescs[1].slot = 1; vbdescs[1].pitch = 12; vbdescs[1].input_rate = (mask & 1) ? SDL_GPU_VERTEXINPUTRATE_VERTEX : SDL_GPU_VERTEXINPUTRATE_INSTANCE;
		vbdescs[2].slot = 2; vbdescs[2].pitch = 16; vbdescs[2].input_rate = (mask & 2) ? SDL_GPU_VERTEXINPUTRATE_VERTEX : SDL_GPU_VERTEXINPUTRATE_INSTANCE;
		vbdescs[3].slot = 3; vbdescs[3].pitch = 8;  vbdescs[3].input_rate = (mask & 4) ? SDL_GPU_VERTEXINPUTRATE_VERTEX : SDL_GPU_VERTEXINPUTRATE_INSTANCE;
		vbdescs[4].slot = 4; vbdescs[4].pitch = 8;  vbdescs[4].input_rate = (mask & 8) ? SDL_GPU_VERTEXINPUTRATE_VERTEX : SDL_GPU_VERTEXINPUTRATE_INSTANCE;

		vattrs[0].location = 0; vattrs[0].buffer_slot = 0; vattrs[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; vattrs[0].offset = 0;
		vattrs[1].location = 1; vattrs[1].buffer_slot = 1; vattrs[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; vattrs[1].offset = 0;
		vattrs[2].location = 2; vattrs[2].buffer_slot = 2; vattrs[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4; vattrs[2].offset = 0;
		vattrs[3].location = 3; vattrs[3].buffer_slot = 3; vattrs[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2; vattrs[3].offset = 0;
		vattrs[4].location = 4; vattrs[4].buffer_slot = 4; vattrs[4].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2; vattrs[4].offset = 0;

		pinfo.vertex_input_state.vertex_buffer_descriptions = vbdescs;
		pinfo.vertex_input_state.num_vertex_buffers = 5;
	}
	pinfo.vertex_input_state.vertex_attributes = vattrs;
	pinfo.vertex_input_state.num_vertex_attributes = 5;

	pinfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
	pinfo.rasterizer_state.cull_mode = (SDL_GPUCullMode)key->cull_mode;
	pinfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
	pinfo.rasterizer_state.enable_depth_clip = true;
	if (key->poly_offset)
	{
		pinfo.rasterizer_state.enable_depth_bias = true;
		pinfo.rasterizer_state.depth_bias_constant_factor = -1.0f;
		pinfo.rasterizer_state.depth_bias_slope_factor = -1.0f;
	}

	pinfo.multisample_state.sample_count = (key->target_mode == 1) ? gpu.hdr_alloc_samples : SDL_GPU_SAMPLECOUNT_1;

	pinfo.depth_stencil_state.enable_depth_test = (key->depth_test != 0);
	pinfo.depth_stencil_state.enable_depth_write = (key->depth_write != 0);
	pinfo.depth_stencil_state.compare_op = (SDL_GPUCompareOp)key->depth_func;

	memset(&cdesc, 0, sizeof(cdesc));
	cdesc.format = (key->target_mode == 1) ? gpu.hdr_format : gpu.swapchain_format;
	cdesc.blend_state.enable_blend = (key->blend_enable != 0);
	cdesc.blend_state.src_color_blendfactor = (SDL_GPUBlendFactor)key->blend_src;
	cdesc.blend_state.dst_color_blendfactor = (SDL_GPUBlendFactor)key->blend_dst;
	cdesc.blend_state.color_blend_op = key->blend_subtract ? SDL_GPU_BLENDOP_REVERSE_SUBTRACT : SDL_GPU_BLENDOP_ADD;
	if (key->target_mode == 1 && key->blend_enable)
	{
		// Preserve opaque linear depth stored in HDR alpha channel during blended 3D draws
		cdesc.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
		cdesc.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
		cdesc.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
	}
	else
	{
		cdesc.blend_state.src_alpha_blendfactor = (SDL_GPUBlendFactor)key->blend_src;
		cdesc.blend_state.dst_alpha_blendfactor = (SDL_GPUBlendFactor)key->blend_dst;
		cdesc.blend_state.alpha_blend_op = key->blend_subtract ? SDL_GPU_BLENDOP_REVERSE_SUBTRACT : SDL_GPU_BLENDOP_ADD;
	}
	cdesc.blend_state.enable_color_write_mask = true;
	cdesc.blend_state.color_write_mask = key->color_mask;
	if (key->target_mode == 1 && key->shader == SDLGPU_SHADER_GENERIC)
		cdesc.blend_state.color_write_mask &= (Uint8)~SDL_GPU_COLORCOMPONENT_A;

	pinfo.target_info.color_target_descriptions = &cdesc;
	pinfo.target_info.num_color_targets = 1;
	pinfo.target_info.depth_stencil_format = gpu.depth_format;
	pinfo.target_info.has_depth_stencil_target = true;

	pipeline = SDL_CreateGPUGraphicsPipeline(gpu.device, &pinfo);
	if (!pipeline)
	{
		Con_Printf("SDLGPU: Failed to create graphics pipeline: %s\n", SDL_GetError());
		return NULL;
	}

	if (gpu.num_psos < MAX_SDLGPU_PSOS)
	{
		gpu.psos[gpu.num_psos].key = *key;
		gpu.psos[gpu.num_psos].pipeline = pipeline;
		gpu.pso_hash[slot] = gpu.num_psos;
		gpu.num_psos++;
	}
	return pipeline;
}

static void SDLGPU_PrewarmPSOs(qboolean hdr_only)
{
	sdlgpu_pso_key_t k;
	static const Uint8 culls[2] = { SDL_GPU_CULLMODE_BACK, SDL_GPU_CULLMODE_NONE };
	static const Uint8 layouts[3] = { 0, 0x1D, 0x15 }; // dynamic, static(N+UV0+UV1), static(N+UV0)
	int ci, li;

	if (!gpu.device || !gpu.vert_shaders[SDLGPU_SHADER_GENERIC])
		return;

	// 1. 2D HUD / Fonts / Menu (swapchain 1x, target_mode = 0)
	if (!hdr_only)
	{
		memset(&k, 0, sizeof(k));
		k.shader = SDLGPU_SHADER_GENERIC;
		k.depth_func = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
		k.cull_mode = SDL_GPU_CULLMODE_NONE;
		k.color_mask = 0x0F;
		k.target_mode = 0;

		// Opaque 2D
		k.blend_enable = 0;
		k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
		k.blend_dst = SDL_GPU_BLENDFACTOR_ZERO;
		SDLGPU_GetOrCreatePSO(&k);

		// Alpha-blended 2D (HUD, fonts, console, menu)
		k.blend_enable = 1;
		k.blend_src = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
		k.blend_dst = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
		SDLGPU_GetOrCreatePSO(&k);

		// Additive 2D (crosshair/glow)
		k.blend_src = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
		k.blend_dst = SDL_GPU_BLENDFACTOR_ONE;
		SDLGPU_GetOrCreatePSO(&k);
		k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
		k.blend_dst = SDL_GPU_BLENDFACTOR_ONE;
		SDLGPU_GetOrCreatePSO(&k);
	}

	// 2. 3D HDR World / Models / Particles / Depth Prepass (target_mode = 1)
	if (!gpu.pso_composite)
		return;

	for (li = 0; li < 3; li++)
	{
		for (ci = 0; ci < 2; ci++)
		{
			// Opaque 3D SURFACE (depth test + depth write)
			memset(&k, 0, sizeof(k));
			k.shader = SDLGPU_SHADER_SURFACE;
			k.blend_enable = 0;
			k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
			k.blend_dst = SDL_GPU_BLENDFACTOR_ZERO;
			k.depth_test = 1;
			k.depth_write = 1;
			k.depth_func = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
			k.cull_mode = culls[ci];
			k.color_mask = 0x0F;
			k.stream_layout = layouts[li];
			k.target_mode = 1;
			SDLGPU_GetOrCreatePSO(&k);

			// Alpha-blended 3D SURFACE (water, glass, transparent models)
			k.blend_enable = 1;
			k.blend_src = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
			k.blend_dst = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
			k.depth_write = 0;
			SDLGPU_GetOrCreatePSO(&k);

			// Additive 3D SURFACE (lights, energy, teleporters)
			k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
			k.blend_dst = SDL_GPU_BLENDFACTOR_ONE;
			SDLGPU_GetOrCreatePSO(&k);

			// Depth prepass
			memset(&k, 0, sizeof(k));
			k.shader = SDLGPU_SHADER_DEPTH;
			k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
			k.blend_dst = SDL_GPU_BLENDFACTOR_ZERO;
			k.depth_test = 1;
			k.depth_write = 1;
			k.depth_func = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
			k.cull_mode = culls[ci];
			k.color_mask = 0;
			k.stream_layout = layouts[li];
			k.target_mode = 1;
			SDLGPU_GetOrCreatePSO(&k);
		}
	}

	// 3D Particles / Sprites / Skybox (GENERIC in HDR 3D)
	memset(&k, 0, sizeof(k));
	k.shader = SDLGPU_SHADER_GENERIC;
	k.depth_test = 1;
	k.depth_write = 0;
	k.depth_func = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
	k.cull_mode = SDL_GPU_CULLMODE_NONE;
	k.color_mask = 0x0F;
	k.target_mode = 1;

	// Alpha particles
	k.blend_enable = 1;
	k.blend_src = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
	k.blend_dst = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
	SDLGPU_GetOrCreatePSO(&k);

	// Additive particles / explosions / beams
	k.blend_src = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
	k.blend_dst = SDL_GPU_BLENDFACTOR_ONE;
	SDLGPU_GetOrCreatePSO(&k);
	k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
	k.blend_dst = SDL_GPU_BLENDFACTOR_ONE;
	SDLGPU_GetOrCreatePSO(&k);

	// Skybox (opaque, no depth write)
	k.blend_enable = 0;
	k.blend_src = SDL_GPU_BLENDFACTOR_ONE;
	k.blend_dst = SDL_GPU_BLENDFACTOR_ZERO;
	SDLGPU_GetOrCreatePSO(&k);
}

static SDL_GPUSampleCount SDLGPU_ChooseSampleCount(void)
{
	int want = r_sdlgpu_msaa.integer;
	if (want >= 4 &&
		SDL_GPUTextureSupportsSampleCount(gpu.device, gpu.hdr_format, SDL_GPU_SAMPLECOUNT_4) &&
		SDL_GPUTextureSupportsSampleCount(gpu.device, gpu.depth_format, SDL_GPU_SAMPLECOUNT_4))
		return SDL_GPU_SAMPLECOUNT_4;
	if (want >= 2 &&
		SDL_GPUTextureSupportsSampleCount(gpu.device, gpu.hdr_format, SDL_GPU_SAMPLECOUNT_2) &&
		SDL_GPUTextureSupportsSampleCount(gpu.device, gpu.depth_format, SDL_GPU_SAMPLECOUNT_2))
		return SDL_GPU_SAMPLECOUNT_2;
	return SDL_GPU_SAMPLECOUNT_1;
}

static void SDLGPU_ReleaseHDRTargets(void)
{
	if (!gpu.device)
		return;
	if (gpu.hdr_msaa_tex)    { SDL_ReleaseGPUTexture(gpu.device, gpu.hdr_msaa_tex);    gpu.hdr_msaa_tex = NULL; }
	if (gpu.hdr_resolve_tex) { SDL_ReleaseGPUTexture(gpu.device, gpu.hdr_resolve_tex); gpu.hdr_resolve_tex = NULL; }
	if (gpu.scene_snap_tex)  { SDL_ReleaseGPUTexture(gpu.device, gpu.scene_snap_tex);  gpu.scene_snap_tex = NULL; }
	if (gpu.hdr_depth_tex)   { SDL_ReleaseGPUTexture(gpu.device, gpu.hdr_depth_tex);   gpu.hdr_depth_tex = NULL; }
	if (gpu.bloom_tex[0])    { SDL_ReleaseGPUTexture(gpu.device, gpu.bloom_tex[0]);    gpu.bloom_tex[0] = NULL; }
	if (gpu.bloom_tex[1])    { SDL_ReleaseGPUTexture(gpu.device, gpu.bloom_tex[1]);    gpu.bloom_tex[1] = NULL; }
	if (gpu.ssao_tex[0])     { SDL_ReleaseGPUTexture(gpu.device, gpu.ssao_tex[0]);     gpu.ssao_tex[0] = NULL; }
	if (gpu.ssao_tex[1])     { SDL_ReleaseGPUTexture(gpu.device, gpu.ssao_tex[1]);     gpu.ssao_tex[1] = NULL; }
	gpu.hdr_width = 0;
	gpu.hdr_height = 0;
	gpu.bloom_width = 0;
	gpu.bloom_height = 0;
	gpu.ssao_width = 0;
	gpu.ssao_height = 0;
}

static qboolean SDLGPU_EnsureHDRTargets(Uint32 w, Uint32 h)
{
	SDL_GPUSampleCount want_samples;
	SDL_GPUTextureCreateInfo tinfo;
	Uint32 bw, bh, want_ssao_div;

	if (w == 0 || h == 0 || !gpu.pso_composite)
		return false;

	want_samples = SDLGPU_ChooseSampleCount();
	if (r_sdlgpu_ssao_scale.integer >= 4)
		want_ssao_div = 4;
	else if (r_sdlgpu_ssao_scale.integer == 2)
		want_ssao_div = 2;
	else
		want_ssao_div = ((Uint64)w * (Uint64)h >= 4000000u) ? 4u : 2u;

	if (gpu.hdr_resolve_tex && gpu.hdr_depth_tex &&
		gpu.hdr_width == w && gpu.hdr_height == h &&
		gpu.hdr_alloc_samples == want_samples &&
		gpu.ssao_alloc_div == want_ssao_div)
		return true;

	// If MSAA sample count changed live, drop cached 3D HDR PSOs so they rebuild with the new sample count
	{
		qboolean samples_changed = (gpu.hdr_alloc_samples != want_samples);
		if (samples_changed)
		{
			int i, dst = 0;
			for (i = 0; i < gpu.num_psos; i++)
			{
				if (gpu.psos[i].key.target_mode == 1)
				{
					if (gpu.psos[i].pipeline)
						SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.psos[i].pipeline);
				}
				else
				{
					if (dst != i)
						gpu.psos[dst] = gpu.psos[i];
					dst++;
				}
			}
			gpu.num_psos = dst;
			SDLGPU_RebuildPSOHash();
		}

		SDLGPU_ReleaseHDRTargets();

		memset(&tinfo, 0, sizeof(tinfo));
		tinfo.type = SDL_GPU_TEXTURETYPE_2D;
		tinfo.format = gpu.hdr_format;
		tinfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
		tinfo.width = w;
		tinfo.height = h;
		tinfo.layer_count_or_depth = 1;
		tinfo.num_levels = 1;
		tinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
		gpu.hdr_resolve_tex = SDL_CreateGPUTexture(gpu.device, &tinfo);

		tinfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
		gpu.scene_snap_tex = SDL_CreateGPUTexture(gpu.device, &tinfo);

		if (want_samples != SDL_GPU_SAMPLECOUNT_1)
		{
			tinfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
			tinfo.sample_count = want_samples;
			gpu.hdr_msaa_tex = SDL_CreateGPUTexture(gpu.device, &tinfo);
		}

		tinfo.format = gpu.depth_format;
		tinfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
		tinfo.sample_count = want_samples;
		gpu.hdr_depth_tex = SDL_CreateGPUTexture(gpu.device, &tinfo);

		bw = (w >= 4) ? (w / 4) : 1;
		bh = (h >= 4) ? (h / 4) : 1;
		tinfo.format = gpu.hdr_format;
		tinfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
		tinfo.width = bw;
		tinfo.height = bh;
		tinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
		gpu.bloom_tex[0] = SDL_CreateGPUTexture(gpu.device, &tinfo);
		gpu.bloom_tex[1] = SDL_CreateGPUTexture(gpu.device, &tinfo);

		{
			Uint32 sw = (w >= want_ssao_div) ? (w / want_ssao_div) : 1;
			Uint32 sh = (h >= want_ssao_div) ? (h / want_ssao_div) : 1;
			tinfo.format = SDL_GPU_TEXTUREFORMAT_R8_UNORM;
			tinfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
			tinfo.width = sw;
			tinfo.height = sh;
			tinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
			gpu.ssao_tex[0] = SDL_CreateGPUTexture(gpu.device, &tinfo);
			gpu.ssao_tex[1] = SDL_CreateGPUTexture(gpu.device, &tinfo);
			gpu.ssao_width = sw;
			gpu.ssao_height = sh;
			gpu.ssao_alloc_div = want_ssao_div;
		}

		if (!gpu.hdr_resolve_tex || !gpu.scene_snap_tex || !gpu.hdr_depth_tex || !gpu.bloom_tex[0] || !gpu.bloom_tex[1] ||
			!gpu.ssao_tex[0] || !gpu.ssao_tex[1] ||
			(want_samples != SDL_GPU_SAMPLECOUNT_1 && !gpu.hdr_msaa_tex))
		{
			SDLGPU_ReleaseHDRTargets();
			return false;
		}

		gpu.hdr_width = w;
		gpu.hdr_height = h;
		gpu.bloom_width = bw;
		gpu.bloom_height = bh;
		gpu.hdr_alloc_samples = want_samples;
		if (samples_changed)
			SDLGPU_PrewarmPSOs(true);
	}
	return true;
}

static SDL_GPUGraphicsPipeline *SDLGPU_CreateShadowPSO(qboolean static_vb)
{
	SDL_GPUGraphicsPipelineCreateInfo pinfo;
	SDL_GPUVertexBufferDescription vbdesc;
	SDL_GPUVertexAttribute vattr;

	memset(&pinfo, 0, sizeof(pinfo));
	pinfo.vertex_shader = gpu.shadow_vert_shader;
	pinfo.fragment_shader = gpu.shadow_frag_shader;
	pinfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

	memset(&vbdesc, 0, sizeof(vbdesc));
	vbdesc.slot = 0;
	vbdesc.pitch = static_vb ? 12u : (Uint32)sizeof(sdlgpu_vertex_t);
	vbdesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
	memset(&vattr, 0, sizeof(vattr));
	vattr.location = 0;
	vattr.buffer_slot = 0;
	vattr.format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
	vattr.offset = static_vb ? 0u : (Uint32)offsetof(sdlgpu_vertex_t, pos);

	pinfo.vertex_input_state.vertex_buffer_descriptions = &vbdesc;
	pinfo.vertex_input_state.num_vertex_buffers = 1;
	pinfo.vertex_input_state.vertex_attributes = &vattr;
	pinfo.vertex_input_state.num_vertex_attributes = 1;

	pinfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
	pinfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
	pinfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
	pinfo.rasterizer_state.enable_depth_clip = true;
	pinfo.rasterizer_state.enable_depth_bias = true;
	pinfo.rasterizer_state.depth_bias_constant_factor = 1.5f;
	pinfo.rasterizer_state.depth_bias_slope_factor = 2.0f;

	pinfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
	pinfo.depth_stencil_state.enable_depth_test = true;
	pinfo.depth_stencil_state.enable_depth_write = true;
	pinfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;

	pinfo.target_info.num_color_targets = 0;
	pinfo.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
	pinfo.target_info.has_depth_stencil_target = true;

	return SDL_CreateGPUGraphicsPipeline(gpu.device, &pinfo);
}

static SDL_GPUGraphicsPipeline *SDLGPU_CreatePostPSO(SDL_GPUShader *frag, SDL_GPUTextureFormat target_fmt)
{
	SDL_GPUGraphicsPipelineCreateInfo pinfo;
	SDL_GPUColorTargetDescription cdesc;

	memset(&pinfo, 0, sizeof(pinfo));
	pinfo.vertex_shader = gpu.post_vert_shader;
	pinfo.fragment_shader = frag;
	pinfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
	pinfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
	pinfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
	pinfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
	pinfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;

	memset(&cdesc, 0, sizeof(cdesc));
	cdesc.format = target_fmt;
	cdesc.blend_state.enable_blend = false;
	cdesc.blend_state.enable_color_write_mask = true;
	cdesc.blend_state.color_write_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B | SDL_GPU_COLORCOMPONENT_A;

	pinfo.target_info.color_target_descriptions = &cdesc;
	pinfo.target_info.num_color_targets = 1;
	pinfo.target_info.has_depth_stencil_target = false;

	return SDL_CreateGPUGraphicsPipeline(gpu.device, &pinfo);
}

static void SDLGPU_InitSamplers(void)
{
	int i;
	for (i = 0; i < 8; i++)
	{
		SDL_GPUSamplerCreateInfo sinfo;
		qboolean linear = (i & 1) != 0;
		qboolean clamp  = (i & 2) != 0;
		qboolean mipmap = (i & 4) != 0;

		memset(&sinfo, 0, sizeof(sinfo));
		sinfo.min_filter = linear ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
		sinfo.mag_filter = linear ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
		sinfo.mipmap_mode = linear ? SDL_GPU_SAMPLERMIPMAPMODE_LINEAR : SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
		sinfo.address_mode_u = clamp ? SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE : SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		sinfo.address_mode_v = clamp ? SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE : SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		sinfo.address_mode_w = clamp ? SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE : SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
		sinfo.min_lod = 0.0f;
		sinfo.max_lod = mipmap ? 16.0f : 0.0f;
		if (linear && mipmap)
		{
			sinfo.enable_anisotropy = true;
			sinfo.max_anisotropy = 8.0f;
		}
		gpu.samplers[i] = SDL_CreateGPUSampler(gpu.device, &sinfo);
	}
}

qboolean SDLGPU_Init(void *sdl_window, int width, int height, qboolean vsync)
{
	SDL_GPUBufferCreateInfo binfo;
	SDL_GPUTransferBufferCreateInfo tinfo;
	unsigned char white_px[4] = {255, 255, 255, 255};
	int sw_w = 0, sw_h = 0;

	memset(&gpu, 0, sizeof(gpu));
	gpu.window = (SDL_Window *)sdl_window;
	gpu.window_width = width;
	gpu.window_height = height;
	gpu.vsync = vsync;

	gpu.device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_MSL, false, NULL);
	if (!gpu.device)
	{
		Con_Printf("SDLGPU: SDL_CreateGPUDevice failed: %s\n", SDL_GetError());
		return false;
	}

	if (!SDL_ClaimWindowForGPUDevice(gpu.device, gpu.window))
	{
		Con_Printf("SDLGPU: SDL_ClaimWindowForGPUDevice failed: %s\n", SDL_GetError());
		SDL_DestroyGPUDevice(gpu.device);
		gpu.device = NULL;
		return false;
	}

	SDLGPU_SetVSync(vsync);

	gpu.swapchain_format = SDL_GetGPUSwapchainTextureFormat(gpu.device, gpu.window);
	if (SDL_GPUTextureSupportsFormat(gpu.device, SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
		gpu.hdr_format = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
	else
		gpu.hdr_format = gpu.swapchain_format;

	if (SDL_GPUTextureSupportsFormat(gpu.device, SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET))
		gpu.depth_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT_S8_UINT;
	else if (SDL_GPUTextureSupportsFormat(gpu.device, SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET))
		gpu.depth_format = SDL_GPU_TEXTUREFORMAT_D24_UNORM_S8_UINT;
	else
		gpu.depth_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

	// Compile native MSL shaders
	gpu.vert_shaders[SDLGPU_SHADER_GENERIC] = SDLGPU_CompileMSL(sdlgpu_msl_generic_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
	gpu.frag_shaders[SDLGPU_SHADER_GENERIC] = SDLGPU_CompileMSL(sdlgpu_msl_generic_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 2, 1);
	gpu.vert_shaders[SDLGPU_SHADER_SURFACE] = SDLGPU_CompileMSL(sdlgpu_msl_surface_vert, SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
	gpu.frag_shaders[SDLGPU_SHADER_SURFACE] = SDLGPU_CompileMSL(sdlgpu_msl_surface_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 10, 2);
	gpu.vert_shaders[SDLGPU_SHADER_DEPTH]   = SDLGPU_CompileMSL(sdlgpu_msl_depth_vert,   SDL_GPU_SHADERSTAGE_VERTEX, 0, 1);
	gpu.frag_shaders[SDLGPU_SHADER_DEPTH]   = SDLGPU_CompileMSL(sdlgpu_msl_depth_frag,   SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 0);

	// Compile depth-only cubemap shadow pass & create 256x256x6 D32_FLOAT shadow cube
	gpu.shadow_vert_shader = SDLGPU_CompileMSL(sdlgpu_msl_shadow_vert, SDL_GPU_SHADERSTAGE_VERTEX,   0, 1);
	gpu.shadow_frag_shader = SDLGPU_CompileMSL(sdlgpu_msl_shadow_frag, SDL_GPU_SHADERSTAGE_FRAGMENT, 0, 0);
	if (gpu.shadow_vert_shader && gpu.shadow_frag_shader &&
		SDL_GPUTextureSupportsFormat(gpu.device, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTURETYPE_CUBE,
			SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
	{
		SDL_GPUTextureCreateInfo sinfo;
		memset(&sinfo, 0, sizeof(sinfo));
		sinfo.type = SDL_GPU_TEXTURETYPE_CUBE;
		sinfo.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
		sinfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
		sinfo.width = 256;
		sinfo.height = 256;
		sinfo.layer_count_or_depth = 6;
		sinfo.num_levels = 1;
		sinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
		gpu.shadow_cube = SDL_CreateGPUTexture(gpu.device, &sinfo);
		if (gpu.shadow_cube)
		{
			gpu.pso_shadow_dyn    = SDLGPU_CreateShadowPSO(false);
			gpu.pso_shadow_static = SDLGPU_CreateShadowPSO(true);
		}
	}

	if (!gpu.vert_shaders[SDLGPU_SHADER_GENERIC] || !gpu.frag_shaders[SDLGPU_SHADER_GENERIC] ||
		!gpu.vert_shaders[SDLGPU_SHADER_SURFACE] || !gpu.frag_shaders[SDLGPU_SHADER_SURFACE] ||
		!gpu.vert_shaders[SDLGPU_SHADER_DEPTH]   || !gpu.frag_shaders[SDLGPU_SHADER_DEPTH])
	{
		Con_Printf("SDLGPU: Shader compilation failed\n");
		SDLGPU_Shutdown();
		return false;
	}

	// Compile post-processing shaders & pipelines (SSAO + HDR Bloom + CAS Sharpening + PBR Neutral Tonemapping)
	gpu.post_vert_shader    = SDLGPU_CompileMSL(sdlgpu_msl_post_vert,          SDL_GPU_SHADERSTAGE_VERTEX,   0, 0);
	gpu.post_bright_frag    = SDLGPU_CompileMSL(sdlgpu_msl_bloom_bright_frag,  SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
	gpu.post_blur_frag      = SDLGPU_CompileMSL(sdlgpu_msl_bloom_blur_frag,    SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
	gpu.post_ssao_frag      = SDLGPU_CompileMSL(sdlgpu_msl_ssao_frag,          SDL_GPU_SHADERSTAGE_FRAGMENT, 1, 1);
	gpu.post_ssao_blur_frag = SDLGPU_CompileMSL(sdlgpu_msl_ssao_blur_frag,     SDL_GPU_SHADERSTAGE_FRAGMENT, 2, 1);
	gpu.post_composite_frag = SDLGPU_CompileMSL(sdlgpu_msl_composite_frag,     SDL_GPU_SHADERSTAGE_FRAGMENT, 3, 1);
	if (gpu.post_vert_shader && gpu.post_bright_frag && gpu.post_blur_frag && gpu.post_composite_frag)
	{
		gpu.pso_bloom_bright = SDLGPU_CreatePostPSO(gpu.post_bright_frag,    gpu.hdr_format);
		gpu.pso_bloom_blur   = SDLGPU_CreatePostPSO(gpu.post_blur_frag,      gpu.hdr_format);
		if (gpu.post_ssao_frag && gpu.post_ssao_blur_frag)
		{
			gpu.pso_ssao      = SDLGPU_CreatePostPSO(gpu.post_ssao_frag,      SDL_GPU_TEXTUREFORMAT_R8_UNORM);
			gpu.pso_ssao_blur = SDLGPU_CreatePostPSO(gpu.post_ssao_blur_frag, SDL_GPU_TEXTUREFORMAT_R8_UNORM);
		}
		gpu.pso_composite    = SDLGPU_CreatePostPSO(gpu.post_composite_frag, gpu.swapchain_format);
	}

	SDLGPU_InitSamplers();

	// Create dynamic GPU vertex & index buffers + staging buffers
	memset(&binfo, 0, sizeof(binfo));
	binfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
	binfo.size = SDLGPU_VBUF_SIZE;
	gpu.vbuf = SDL_CreateGPUBuffer(gpu.device, &binfo);

	binfo.usage = SDL_GPU_BUFFERUSAGE_INDEX;
	binfo.size = SDLGPU_IBUF_SIZE;
	gpu.ibuf = SDL_CreateGPUBuffer(gpu.device, &binfo);

	memset(&tinfo, 0, sizeof(tinfo));
	tinfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
	tinfo.size = SDLGPU_VBUF_SIZE;
	gpu.vtransfer = SDL_CreateGPUTransferBuffer(gpu.device, &tinfo);

	tinfo.size = SDLGPU_IBUF_SIZE;
	gpu.itransfer = SDL_CreateGPUTransferBuffer(gpu.device, &tinfo);

	tinfo.size = SDLGPU_UPLOAD_BUF_SIZE;
	gpu.upload_transfer = SDL_CreateGPUTransferBuffer(gpu.device, &tinfo);

	gpu.max_cmds = 2048;
	gpu.cmds = (sdlgpu_cmd_t *)malloc(gpu.max_cmds * sizeof(sdlgpu_cmd_t));

	if (!gpu.vbuf || !gpu.ibuf || !gpu.vtransfer || !gpu.itransfer || !gpu.upload_transfer || !gpu.cmds)
	{
		Con_Printf("SDLGPU: Failed to allocate GPU frame buffers\n");
		SDLGPU_Shutdown();
		return false;
	}

	SDLGPU_RebuildPSOHash();
	gpu.hdr_alloc_samples = SDLGPU_ChooseSampleCount();

	SDL_GetWindowSizeInPixels(gpu.window, &sw_w, &sw_h);
	if (sw_w > 0 && sw_h > 0)
		SDLGPU_EnsureDepthTexture((Uint32)sw_w, (Uint32)sw_h);

	gpu.initialized = true;

	// Create default 1x1 white fallback texture
	gpu.white_texnum = SDLGPU_CreateTexture2D(1, 1, 1, TEXTYPE_RGBA, TEXF_CLAMP);
	SDLGPU_UploadTexture2DMip(gpu.white_texnum, 0, 0, 0, 1, 1, white_px, 4, TEXTYPE_RGBA);

	// Create 48-byte default attribute constant buffer (normal=(0,0,1,0), color=(1,1,1,1), uv=(0,0,0,0))
	{
		static const float def_attrs[12] = {
			0.0f, 0.0f, 1.0f, 0.0f,
			1.0f, 1.0f, 1.0f, 1.0f,
			0.0f, 0.0f, 0.0f, 0.0f
		};
		gpu.default_attr_buf = (SDL_GPUBuffer *)SDLGPU_CreateBuffer(def_attrs, sizeof(def_attrs), false);
	}

	// Pre-warm common Metal PSOs to eliminate mid-match shader pipeline hitches
	SDLGPU_PrewarmPSOs(false);

	// Initialize default state shadow
	gpu.vp_w = width;
	gpu.vp_h = height;
	gpu.vp_znear = 0.0f;
	gpu.vp_zfar = 1.0f;
	gpu.blend_src = GL_ONE;
	gpu.blend_dst = GL_ZERO;
	gpu.depth_write = true;
	gpu.depth_test = false;
	gpu.depth_func = GL_LEQUAL;
	gpu.cull_face = GL_NONE;
	gpu.color_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B | SDL_GPU_COLORCOMPONENT_A;
	gpu.color4f[0] = gpu.color4f[1] = gpu.color4f[2] = gpu.color4f[3] = 1.0f;
	gpu.generic_alpha_mul = 1.0f;

	Con_Printf("SDL_GPU initialized using driver: %s (swapchain format %d, depth format %d, %d PSOs prewarmed)\n",
		SDLGPU_GetDriverName(), (int)gpu.swapchain_format, (int)gpu.depth_format, gpu.num_psos);
	return true;
}

void SDLGPU_Shutdown(void)
{
	int i;

	if (gpu.device)
	{
		SDL_WaitForGPUIdle(gpu.device);

		for (i = 0; i < gpu.num_psos; i++)
			if (gpu.psos[i].pipeline)
				SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.psos[i].pipeline);
		gpu.num_psos = 0;

		for (i = 1; i < MAX_SDLGPU_TEXTURES; i++)
		{
			if (gpu.textures[i].used && gpu.textures[i].texture)
				SDL_ReleaseGPUTexture(gpu.device, gpu.textures[i].texture);
			gpu.textures[i].used = false;
			gpu.textures[i].texture = NULL;
		}

		for (i = 0; i < MAX_SDLGPU_SAMPLERS; i++)
			if (gpu.samplers[i])
				SDL_ReleaseGPUSampler(gpu.device, gpu.samplers[i]);

		for (i = 0; i < SDLGPU_SHADER_COUNT; i++)
		{
			if (gpu.vert_shaders[i])
				SDL_ReleaseGPUShader(gpu.device, gpu.vert_shaders[i]);
			if (gpu.frag_shaders[i])
				SDL_ReleaseGPUShader(gpu.device, gpu.frag_shaders[i]);
		}

		if (gpu.pso_bloom_bright)    SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_bloom_bright);
		if (gpu.pso_bloom_blur)      SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_bloom_blur);
		if (gpu.pso_ssao)            SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_ssao);
		if (gpu.pso_ssao_blur)       SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_ssao_blur);
		if (gpu.pso_composite)       SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_composite);
		if (gpu.pso_shadow_dyn)      SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_shadow_dyn);
		if (gpu.pso_shadow_static)   SDL_ReleaseGPUGraphicsPipeline(gpu.device, gpu.pso_shadow_static);
		if (gpu.shadow_vert_shader)  SDL_ReleaseGPUShader(gpu.device, gpu.shadow_vert_shader);
		if (gpu.shadow_frag_shader)  SDL_ReleaseGPUShader(gpu.device, gpu.shadow_frag_shader);
		if (gpu.shadow_cube)         SDL_ReleaseGPUTexture(gpu.device, gpu.shadow_cube);
		if (gpu.post_vert_shader)    SDL_ReleaseGPUShader(gpu.device, gpu.post_vert_shader);
		if (gpu.post_bright_frag)    SDL_ReleaseGPUShader(gpu.device, gpu.post_bright_frag);
		if (gpu.post_blur_frag)      SDL_ReleaseGPUShader(gpu.device, gpu.post_blur_frag);
		if (gpu.post_ssao_frag)      SDL_ReleaseGPUShader(gpu.device, gpu.post_ssao_frag);
		if (gpu.post_ssao_blur_frag) SDL_ReleaseGPUShader(gpu.device, gpu.post_ssao_blur_frag);
		if (gpu.post_composite_frag) SDL_ReleaseGPUShader(gpu.device, gpu.post_composite_frag);
		SDLGPU_ReleaseHDRTargets();

		if (gpu.vmap && gpu.vtransfer)
		{
			SDL_UnmapGPUTransferBuffer(gpu.device, gpu.vtransfer);
			gpu.vmap = NULL;
		}
		if (gpu.imap && gpu.itransfer)
		{
			SDL_UnmapGPUTransferBuffer(gpu.device, gpu.itransfer);
			gpu.imap = NULL;
		}
		if (gpu.upload_map && gpu.upload_transfer)
		{
			SDL_UnmapGPUTransferBuffer(gpu.device, gpu.upload_transfer);
			gpu.upload_map = NULL;
		}
		if (gpu.depth_texture)
			SDL_ReleaseGPUTexture(gpu.device, gpu.depth_texture);
		if (gpu.vbuf)
			SDL_ReleaseGPUBuffer(gpu.device, gpu.vbuf);
		if (gpu.ibuf)
			SDL_ReleaseGPUBuffer(gpu.device, gpu.ibuf);
		if (gpu.default_attr_buf)
			SDL_ReleaseGPUBuffer(gpu.device, gpu.default_attr_buf);
		if (gpu.vtransfer)
			SDL_ReleaseGPUTransferBuffer(gpu.device, gpu.vtransfer);
		if (gpu.itransfer)
			SDL_ReleaseGPUTransferBuffer(gpu.device, gpu.itransfer);
		if (gpu.upload_transfer)
			SDL_ReleaseGPUTransferBuffer(gpu.device, gpu.upload_transfer);
		if (gpu.window)
			SDL_ReleaseWindowFromGPUDevice(gpu.device, gpu.window);
		SDL_DestroyGPUDevice(gpu.device);
	}

	if (gpu.cmds)   free(gpu.cmds);

	memset(&gpu, 0, sizeof(gpu));
}

void SDLGPU_Resize(int width, int height)
{
	gpu.window_width = width;
	gpu.window_height = height;
}

void SDLGPU_SetVSync(qboolean vsync)
{
	SDL_GPUPresentMode mode = SDL_GPU_PRESENTMODE_VSYNC;
	int req = vid_sdlgpu_presentmode.integer;
	int maxf = vid_sdlgpu_maxframes.integer;
	if (!gpu.device || !gpu.window)
		return;
	gpu.vsync = vsync;
	gpu.last_presentmode = req;
	gpu.last_maxframes = maxf;
	if (req == 1)
	{
		mode = SDL_GPU_PRESENTMODE_VSYNC;
	}
	else if (req == 2)
	{
		if (SDL_WindowSupportsGPUPresentMode(gpu.device, gpu.window, SDL_GPU_PRESENTMODE_MAILBOX))
			mode = SDL_GPU_PRESENTMODE_MAILBOX;
		else if (SDL_WindowSupportsGPUPresentMode(gpu.device, gpu.window, SDL_GPU_PRESENTMODE_IMMEDIATE))
			mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		else
			mode = SDL_GPU_PRESENTMODE_VSYNC;
	}
	else if (req == 3)
	{
		if (SDL_WindowSupportsGPUPresentMode(gpu.device, gpu.window, SDL_GPU_PRESENTMODE_IMMEDIATE))
			mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		else if (SDL_WindowSupportsGPUPresentMode(gpu.device, gpu.window, SDL_GPU_PRESENTMODE_MAILBOX))
			mode = SDL_GPU_PRESENTMODE_MAILBOX;
		else
			mode = SDL_GPU_PRESENTMODE_VSYNC;
	}
	else
	{
		// Auto: honor vid_vsync
		if (vsync)
			mode = SDL_GPU_PRESENTMODE_VSYNC;
		else if (SDL_WindowSupportsGPUPresentMode(gpu.device, gpu.window, SDL_GPU_PRESENTMODE_IMMEDIATE))
			mode = SDL_GPU_PRESENTMODE_IMMEDIATE;
		else if (SDL_WindowSupportsGPUPresentMode(gpu.device, gpu.window, SDL_GPU_PRESENTMODE_MAILBOX))
			mode = SDL_GPU_PRESENTMODE_MAILBOX;
		else
			mode = SDL_GPU_PRESENTMODE_VSYNC;
	}
	SDL_SetGPUSwapchainParameters(gpu.device, gpu.window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode);
	if (maxf < 1 || maxf > 3)
		maxf = (mode == SDL_GPU_PRESENTMODE_VSYNC) ? 1 : 3;
	SDL_SetGPUAllowedFramesInFlight(gpu.device, (Uint32)maxf);
}

const char *SDLGPU_GetDriverName(void)
{
	if (!gpu.device)
		return "none";
	return SDL_GetGPUDeviceDriver(gpu.device);
}

void SDLGPU_BeginFrame(void)
{
	if (gpu.vmap && gpu.vtransfer)
	{
		SDL_UnmapGPUTransferBuffer(gpu.device, gpu.vtransfer);
		gpu.vmap = NULL;
	}
	if (gpu.imap && gpu.itransfer)
	{
		SDL_UnmapGPUTransferBuffer(gpu.device, gpu.itransfer);
		gpu.imap = NULL;
	}
	gpu.num_cmds = 0;
	gpu.vbuf_verts_used = 0;
	gpu.vbuf_used = 0;
	gpu.ibuf_used = 0;
	gpu.vbuf_uploaded = 0;
	gpu.ibuf_uploaded = 0;
	gpu.frame_presented = false;
}

static sdlgpu_cmd_t *SDLGPU_AllocCmd(void)
{
	if (gpu.num_cmds >= gpu.max_cmds)
	{
		gpu.max_cmds *= 2;
		gpu.cmds = (sdlgpu_cmd_t *)realloc(gpu.cmds, gpu.max_cmds * sizeof(sdlgpu_cmd_t));
		if (!gpu.cmds)
			Sys_Error("SDLGPU_AllocCmd: out of memory");
	}
	return &gpu.cmds[gpu.num_cmds++];
}

void SDLGPU_Clear(int mask, const float *colorvalue, float depthvalue, int stencilvalue)
{
	sdlgpu_cmd_t *cmd;
	if (!gpu.initialized)
		return;
	if (gpu.frame_presented)
		SDLGPU_BeginFrame();
	cmd = SDLGPU_AllocCmd();
	memset(cmd, 0, sizeof(*cmd));
	cmd->type = SDLGPU_CMD_CLEAR;
	cmd->clear_mask = mask;
	if (colorvalue)
	{
		cmd->clear_color[0] = colorvalue[0];
		cmd->clear_color[1] = colorvalue[1];
		cmd->clear_color[2] = colorvalue[2];
		cmd->clear_color[3] = colorvalue[3];
	}
	else
	{
		cmd->clear_color[0] = 0.0f;
		cmd->clear_color[1] = 0.0f;
		cmd->clear_color[2] = 0.0f;
		cmd->clear_color[3] = 1.0f;
	}
	cmd->clear_depth = depthvalue;
	cmd->clear_stencil = stencilvalue;
}

void SDLGPU_End3DScene(void)
{
	sdlgpu_cmd_t *cmd;
	if (!gpu.initialized || gpu.frame_presented || !gpu.pso_composite)
		return;
	cmd = SDLGPU_AllocCmd();
	cmd->type = SDLGPU_CMD_POSTPROCESS;
}

void SDLGPU_SetViewport(int x, int y, int width, int height, float znear, float zfar)
{
	gpu.vp_x = x;
	gpu.vp_y = y;
	gpu.vp_w = width;
	gpu.vp_h = height;
	gpu.vp_znear = znear;
	gpu.vp_zfar = zfar;
}

void SDLGPU_SetScissor(int x, int y, int width, int height)
{
	gpu.sc_x = x;
	gpu.sc_y = y;
	gpu.sc_w = width;
	gpu.sc_h = height;
}

void SDLGPU_SetScissorTest(qboolean enable)
{
	gpu.scissor_enable = enable;
}

void SDLGPU_SetBlendFunc(int src, int dst)
{
	gpu.blend_src = src;
	gpu.blend_dst = dst;
}

void SDLGPU_SetBlendSubtract(qboolean subtract)
{
	gpu.blend_subtract = subtract;
}

void SDLGPU_SetDepthMask(qboolean write)
{
	gpu.depth_write = write;
}

void SDLGPU_SetDepthTest(qboolean enable)
{
	gpu.depth_test = enable;
}

void SDLGPU_SetDepthFunc(int glfunc)
{
	gpu.depth_func = glfunc;
}

void SDLGPU_SetDepthRange(float znear, float zfar)
{
	gpu.vp_znear = znear;
	gpu.vp_zfar = zfar;
}

void SDLGPU_SetCullFace(int glcull)
{
	gpu.cull_face = glcull;
}

void SDLGPU_SetColorMask(int r, int g, int b, int a)
{
	gpu.color_mask =
		(r ? SDL_GPU_COLORCOMPONENT_R : 0) |
		(g ? SDL_GPU_COLORCOMPONENT_G : 0) |
		(b ? SDL_GPU_COLORCOMPONENT_B : 0) |
		(a ? SDL_GPU_COLORCOMPONENT_A : 0);
}

void SDLGPU_SetPolygonOffset(float factor, float units)
{
	gpu.poly_offset_enable = (factor != 0.0f || units != 0.0f);
}

void SDLGPU_SetAlphaTest(qboolean enable)
{
	gpu.alpha_test = enable;
}

void SDLGPU_SetColor(float r, float g, float b, float a)
{
	gpu.color4f[0] = r;
	gpu.color4f[1] = g;
	gpu.color4f[2] = b;
	gpu.color4f[3] = a;
}

void SDLGPU_SetupGeneric(int tex0, qboolean suppress_tex_alpha, float alpha_mul)
{
	gpu.current_shader = SDLGPU_SHADER_GENERIC;
	gpu.generic_tex0 = tex0;
	gpu.generic_suppress_alpha = suppress_tex_alpha;
	gpu.generic_alpha_mul = alpha_mul;
}

void SDLGPU_SetupSurface(const sdlgpu_surface_params_t *params)
{
	gpu.current_shader = SDLGPU_SHADER_SURFACE;
	gpu.surface_params = *params;
}

void SDLGPU_SetDynamicLights(int count, const float *pos_radius4f, const float *color4f)
{
	int i;
	if (!gpu.initialized)
		return;
	if (!r_sdlgpu_dlights.integer || count <= 0 || !pos_radius4f || !color4f)
	{
		gpu.dlights.meta[0] = 0.0f;
		return;
	}
	if (count > SDLGPU_MAX_DLIGHTS)
		count = SDLGPU_MAX_DLIGHTS;
	gpu.dlights.meta[0] = (float)count;
	gpu.dlights.meta[1] = r_refdef.view.origin[0];
	gpu.dlights.meta[2] = r_refdef.view.origin[1];
	gpu.dlights.meta[3] = r_refdef.view.origin[2];
	for (i = 0; i < count; i++)
	{
		memcpy(gpu.dlights.pos_radius[i], pos_radius4f + i * 4, sizeof(float[4]));
		memcpy(gpu.dlights.color[i], color4f + i * 4, sizeof(float[4]));
	}
}

void SDLGPU_SetShadowCasters(int count, const float *pos_radius4f)
{
	int i;
	if (!gpu.initialized)
		return;
	if (!r_sdlgpu_shadows.integer || count <= 0 || !pos_radius4f)
	{
		gpu.dlights.shadow_meta[0] = 0.0f;
		return;
	}
	if (count > SDLGPU_MAX_SHADOWS)
		count = SDLGPU_MAX_SHADOWS;
	gpu.dlights.shadow_meta[0] = (float)count;
	for (i = 0; i < count; i++)
		memcpy(gpu.dlights.shadows[i], pos_radius4f + i * 4, sizeof(float[4]));
}

void SDLGPU_SetupDepth(void)
{
	gpu.current_shader = SDLGPU_SHADER_DEPTH;
}

void SDLGPU_Draw(
	int firstvertex, int numvertices, int numtriangles,
	const int *element3i, void *element3i_vb, size_t element3i_offset,
	const unsigned short *element3s, void *element3s_vb, size_t element3s_offset,
	const void *vertex_ptr, size_t vertex_stride, void *vertex_vb, size_t vertex_vb_offset,
	const void *color_ptr, size_t color_stride, int color_components, int color_gltype, void *color_vb, size_t color_vb_offset,
	const void *normal_ptr, size_t normal_stride, void *normal_vb, size_t normal_vb_offset,
	const void *uv0_ptr, size_t uv0_stride, void *uv0_vb, size_t uv0_vb_offset,
	const void *uv1_ptr, size_t uv1_stride, void *uv1_vb, size_t uv1_vb_offset,
	const float *mvp16f)
{
	Uint32 num_indices;
	Uint32 vb_bytes, ib_bytes;
	Uint32 vb_off, ib_off;
	sdlgpu_vertex_t *dstv;
	sdlgpu_cmd_t *cmd;
	int i;
	qboolean use_index32;
	qboolean use_static_vb;

	if (!gpu.initialized || (!vertex_ptr && !vertex_vb) || numvertices <= 0 || numtriangles <= 0)
		return;

	if (gpu.frame_presented)
		SDLGPU_BeginFrame();

	num_indices = (Uint32)(numtriangles * 3);

	// Check if we can render directly from GPU-resident static vertex buffers (zero CPU vertex copy!)
	use_static_vb = (
		vertex_vb != NULL && vertex_stride == 12 && gpu.default_attr_buf != NULL &&
		(gpu.current_shader != SDLGPU_SHADER_GENERIC || color_ptr != NULL) &&
		(!normal_ptr || (normal_vb != NULL && normal_stride == 12)) &&
		(!color_ptr  || (color_vb  != NULL && color_stride  == 16 && color_gltype == GL_FLOAT && color_components == 4)) &&
		(!uv0_ptr    || (uv0_vb    != NULL && uv0_stride    == 8)) &&
		(!uv1_ptr    || (uv1_vb    != NULL && uv1_stride    == 8))
	);

	if (use_static_vb)
	{
		SDL_GPUBuffer *static_ib = NULL;
		Uint32 static_ib_off = 0;
		Uint32 cmd_first_index = 0;
		Uint8 mask = 0;

		if (element3s_vb)
		{
			static_ib = (SDL_GPUBuffer *)element3s_vb;
			static_ib_off = (Uint32)element3s_offset;
			use_index32 = false;
		}
		else if (element3i_vb)
		{
			static_ib = (SDL_GPUBuffer *)element3i_vb;
			static_ib_off = (Uint32)element3i_offset;
			use_index32 = true;
		}
		else
		{
			// Dynamic index subset over static vertex buffers: only copy the small index array!
			use_index32 = (element3s == NULL && (element3i != NULL || (firstvertex + numvertices) > 65535));
			ib_bytes = num_indices * (use_index32 ? 4u : 2u);
			ib_off = (gpu.ibuf_used + 3u) & ~3u;
			if (ib_off + ib_bytes > SDLGPU_IBUF_SIZE)
				return;
			if (!gpu.imap)
				gpu.imap = (unsigned char *)SDL_MapGPUTransferBuffer(gpu.device, gpu.itransfer, gpu.ibuf_uploaded == 0);
			if (!gpu.imap)
				return;
			if (use_index32)
			{
				Uint32 *dsti = (Uint32 *)(gpu.imap + ib_off);
				if (element3i)
					memcpy(dsti, element3i, num_indices * sizeof(Uint32));
				else
					for (i = 0; i < (int)num_indices; i++)
						dsti[i] = (Uint32)(firstvertex + i);
				cmd_first_index = ib_off >> 2;
			}
			else
			{
				Uint16 *dsti = (Uint16 *)(gpu.imap + ib_off);
				if (element3s)
					memcpy(dsti, element3s, num_indices * sizeof(Uint16));
				else
					for (i = 0; i < (int)num_indices; i++)
						dsti[i] = (Uint16)(firstvertex + i);
				cmd_first_index = ib_off >> 1;
			}
			gpu.ibuf_used = ib_off + ib_bytes;
		}

		cmd = SDLGPU_AllocCmd();
		cmd->type = SDLGPU_CMD_DRAW;
		cmd->vertex_offset = 0;
		cmd->first_index = cmd_first_index;
		cmd->num_indices = num_indices;
		cmd->use_index32 = use_index32;
		cmd->static_ib = static_ib;
		cmd->static_ib_offset = static_ib_off;

		cmd->static_vbs[0] = (SDL_GPUBuffer *)vertex_vb;
		cmd->static_vb_offsets[0] = (Uint32)vertex_vb_offset;
		if (normal_ptr) { mask |= 1; cmd->static_vbs[1] = (SDL_GPUBuffer *)normal_vb; cmd->static_vb_offsets[1] = (Uint32)normal_vb_offset; }
		else            {            cmd->static_vbs[1] = gpu.default_attr_buf;        cmd->static_vb_offsets[1] = 0; }
		if (color_ptr)  { mask |= 2; cmd->static_vbs[2] = (SDL_GPUBuffer *)color_vb;  cmd->static_vb_offsets[2] = (Uint32)color_vb_offset; }
		else            {            cmd->static_vbs[2] = gpu.default_attr_buf;        cmd->static_vb_offsets[2] = 16; }
		if (uv0_ptr)    { mask |= 4; cmd->static_vbs[3] = (SDL_GPUBuffer *)uv0_vb;    cmd->static_vb_offsets[3] = (Uint32)uv0_vb_offset; }
		else            {            cmd->static_vbs[3] = gpu.default_attr_buf;        cmd->static_vb_offsets[3] = 32; }
		if (uv1_ptr)    { mask |= 8; cmd->static_vbs[4] = (SDL_GPUBuffer *)uv1_vb;    cmd->static_vb_offsets[4] = (Uint32)uv1_vb_offset; }
		else            {            cmd->static_vbs[4] = gpu.default_attr_buf;        cmd->static_vb_offsets[4] = 32; }

		memset(&cmd->pso_key, 0, sizeof(cmd->pso_key));
		cmd->pso_key.stream_layout = (Uint8)(0x10 | mask);
		goto finish_draw_cmd;
	}

	if (!vertex_ptr)
		return;

	use_index32 = (numvertices > 65535);
	vb_bytes = (Uint32)numvertices * (Uint32)sizeof(sdlgpu_vertex_t);
	ib_bytes = num_indices * (use_index32 ? 4u : 2u);

	vb_off = gpu.vbuf_verts_used * (Uint32)sizeof(sdlgpu_vertex_t);
	ib_off = (gpu.ibuf_used + 3u) & ~3u;

	if (vb_off + vb_bytes > SDLGPU_VBUF_SIZE || ib_off + ib_bytes > SDLGPU_IBUF_SIZE)
	{
		// Frame staging buffer full; skip draw cleanly rather than corrupting memory
		return;
	}

	if (!gpu.vmap)
		gpu.vmap = (unsigned char *)SDL_MapGPUTransferBuffer(gpu.device, gpu.vtransfer, gpu.vbuf_uploaded == 0);
	if (!gpu.imap)
		gpu.imap = (unsigned char *)SDL_MapGPUTransferBuffer(gpu.device, gpu.itransfer, gpu.ibuf_uploaded == 0);
	if (!gpu.vmap || !gpu.imap)
		return;

	// Pack vertices [firstvertex .. firstvertex + numvertices) directly into GPU transfer buffer
	dstv = (sdlgpu_vertex_t *)(gpu.vmap + vb_off);
	if (gpu.current_shader == SDLGPU_SHADER_SURFACE && normal_ptr && uv0_ptr && !color_ptr && vertex_stride == 12 && normal_stride == 12 && uv0_stride == 8 && (!uv1_ptr || uv1_stride == 8))
	{
		// Fast unbranched path for 3D lightmapped & directional-lit meshes (world BSP, models)
		const float *vp = (const float *)vertex_ptr + (size_t)firstvertex * 3;
		const float *np = (const float *)normal_ptr + (size_t)firstvertex * 3;
		const float *tp = (const float *)uv0_ptr + (size_t)firstvertex * 2;
		const float *lp = uv1_ptr ? ((const float *)uv1_ptr + (size_t)firstvertex * 2) : NULL;
#ifdef SDLGPU_USE_NEON
		float32x4_t vcolor = vld1q_f32(gpu.color4f);
		if (lp)
		{
			for (i = 0; i < numvertices; i++)
			{
				dstv[i].pos[0] = vp[0]; dstv[i].pos[1] = vp[1]; dstv[i].pos[2] = vp[2]; vp += 3;
				dstv[i].normal[0] = np[0]; dstv[i].normal[1] = np[1]; dstv[i].normal[2] = np[2]; np += 3;
				vst1q_f32(dstv[i].color, vcolor);
				vst1q_f32(dstv[i].uv0, vcombine_f32(vld1_f32(tp), vld1_f32(lp)));
				tp += 2; lp += 2;
			}
		}
		else
		{
			float32x2_t vzero2 = vdup_n_f32(0.0f);
			for (i = 0; i < numvertices; i++)
			{
				dstv[i].pos[0] = vp[0]; dstv[i].pos[1] = vp[1]; dstv[i].pos[2] = vp[2]; vp += 3;
				dstv[i].normal[0] = np[0]; dstv[i].normal[1] = np[1]; dstv[i].normal[2] = np[2]; np += 3;
				vst1q_f32(dstv[i].color, vcolor);
				vst1q_f32(dstv[i].uv0, vcombine_f32(vld1_f32(tp), vzero2));
				tp += 2;
			}
		}
#else
		const float cr = gpu.color4f[0], cg = gpu.color4f[1], cb = gpu.color4f[2], ca = gpu.color4f[3];
		if (lp)
		{
			for (i = 0; i < numvertices; i++)
			{
				dstv[i].pos[0] = vp[0]; dstv[i].pos[1] = vp[1]; dstv[i].pos[2] = vp[2]; vp += 3;
				dstv[i].normal[0] = np[0]; dstv[i].normal[1] = np[1]; dstv[i].normal[2] = np[2]; np += 3;
				dstv[i].color[0] = cr; dstv[i].color[1] = cg; dstv[i].color[2] = cb; dstv[i].color[3] = ca;
				dstv[i].uv0[0] = tp[0]; dstv[i].uv0[1] = tp[1]; tp += 2;
				dstv[i].uv1[0] = lp[0]; dstv[i].uv1[1] = lp[1]; lp += 2;
			}
		}
		else
		{
			for (i = 0; i < numvertices; i++)
			{
				dstv[i].pos[0] = vp[0]; dstv[i].pos[1] = vp[1]; dstv[i].pos[2] = vp[2]; vp += 3;
				dstv[i].normal[0] = np[0]; dstv[i].normal[1] = np[1]; dstv[i].normal[2] = np[2]; np += 3;
				dstv[i].color[0] = cr; dstv[i].color[1] = cg; dstv[i].color[2] = cb; dstv[i].color[3] = ca;
				dstv[i].uv0[0] = tp[0]; dstv[i].uv0[1] = tp[1]; tp += 2;
				dstv[i].uv1[0] = 0.0f; dstv[i].uv1[1] = 0.0f;
			}
		}
#endif
	}
	else if (gpu.current_shader == SDLGPU_SHADER_GENERIC && !normal_ptr && !uv1_ptr && color_ptr && uv0_ptr &&
		vertex_stride == 36 && color_stride == 36 && uv0_stride == 36 &&
		color_components == 4 && (color_gltype & ~0x80000000) == GL_FLOAT)
	{
		// Fast unbranched path for r_vertexgeneric_t (particles, beams, HUD, fonts)
		const unsigned char *vp = (const unsigned char *)vertex_ptr + (size_t)firstvertex * 36;
		const unsigned char *cp = (const unsigned char *)color_ptr  + (size_t)firstvertex * 36;
		const unsigned char *tp = (const unsigned char *)uv0_ptr    + (size_t)firstvertex * 36;
#ifdef SDLGPU_USE_NEON
		float32x2_t vzero2 = vdup_n_f32(0.0f);
		for (i = 0; i < numvertices; i++)
		{
			const float *v = (const float *)vp;
			dstv[i].pos[0] = v[0]; dstv[i].pos[1] = v[1]; dstv[i].pos[2] = v[2];
			dstv[i].normal[0] = 0.0f; dstv[i].normal[1] = 0.0f; dstv[i].normal[2] = 1.0f;
			vst1q_f32(dstv[i].color, vld1q_f32((const float *)cp));
			vst1q_f32(dstv[i].uv0, vcombine_f32(vld1_f32((const float *)tp), vzero2));
			vp += 36; cp += 36; tp += 36;
		}
#else
		for (i = 0; i < numvertices; i++)
		{
			const float *v = (const float *)vp;
			const float *c = (const float *)cp;
			const float *t = (const float *)tp;
			dstv[i].pos[0] = v[0]; dstv[i].pos[1] = v[1]; dstv[i].pos[2] = v[2];
			dstv[i].normal[0] = 0.0f; dstv[i].normal[1] = 0.0f; dstv[i].normal[2] = 1.0f;
			dstv[i].color[0] = c[0]; dstv[i].color[1] = c[1]; dstv[i].color[2] = c[2]; dstv[i].color[3] = c[3];
			dstv[i].uv0[0] = t[0]; dstv[i].uv0[1] = t[1];
			dstv[i].uv1[0] = 0.0f; dstv[i].uv1[1] = 0.0f;
			vp += 36; cp += 36; tp += 36;
		}
#endif
	}
	else if (gpu.current_shader == SDLGPU_SHADER_DEPTH && vertex_stride == 12)
	{
		// Fast unbranched path for depth-only prepass
		const float *vp = (const float *)vertex_ptr + (size_t)firstvertex * 3;
		for (i = 0; i < numvertices; i++)
		{
			dstv[i].pos[0] = vp[0]; dstv[i].pos[1] = vp[1]; dstv[i].pos[2] = vp[2]; vp += 3;
		}
	}
	else
	{
		for (i = 0; i < numvertices; i++)
		{
			int vi = firstvertex + i;
			const float *vp = (const float *)((const unsigned char *)vertex_ptr + (size_t)vi * vertex_stride);
			dstv[i].pos[0] = vp[0];
			dstv[i].pos[1] = vp[1];
			dstv[i].pos[2] = vp[2];

			if (normal_ptr)
			{
				const float *np = (const float *)((const unsigned char *)normal_ptr + (size_t)vi * normal_stride);
				dstv[i].normal[0] = np[0];
				dstv[i].normal[1] = np[1];
				dstv[i].normal[2] = np[2];
			}
			else
			{
				dstv[i].normal[0] = 0.0f;
				dstv[i].normal[1] = 0.0f;
				dstv[i].normal[2] = 1.0f;
			}

			if (color_ptr)
			{
				const unsigned char *cp = (const unsigned char *)color_ptr + (size_t)vi * color_stride;
				if ((color_gltype & ~0x80000000) == GL_UNSIGNED_BYTE)
				{
					dstv[i].color[0] = cp[0] * (1.0f / 255.0f);
					dstv[i].color[1] = cp[1] * (1.0f / 255.0f);
					dstv[i].color[2] = cp[2] * (1.0f / 255.0f);
					dstv[i].color[3] = (color_components >= 4) ? (cp[3] * (1.0f / 255.0f)) : 1.0f;
				}
				else
				{
					const float *fp = (const float *)cp;
					dstv[i].color[0] = fp[0];
					dstv[i].color[1] = fp[1];
					dstv[i].color[2] = fp[2];
					dstv[i].color[3] = (color_components >= 4) ? fp[3] : 1.0f;
				}
			}
			else
			{
				dstv[i].color[0] = gpu.color4f[0];
				dstv[i].color[1] = gpu.color4f[1];
				dstv[i].color[2] = gpu.color4f[2];
				dstv[i].color[3] = gpu.color4f[3];
			}

			if (uv0_ptr)
			{
				const float *tp = (const float *)((const unsigned char *)uv0_ptr + (size_t)vi * uv0_stride);
				dstv[i].uv0[0] = tp[0];
				dstv[i].uv0[1] = tp[1];
			}
			else
			{
				dstv[i].uv0[0] = 0.0f;
				dstv[i].uv0[1] = 0.0f;
			}

			if (uv1_ptr)
			{
				const float *lp = (const float *)((const unsigned char *)uv1_ptr + (size_t)vi * uv1_stride);
				dstv[i].uv1[0] = lp[0];
				dstv[i].uv1[1] = lp[1];
			}
			else
			{
				dstv[i].uv1[0] = 0.0f;
				dstv[i].uv1[1] = 0.0f;
			}
		}
	}

	// Pack indices rebased by -firstvertex directly into GPU transfer buffer
	if (use_index32)
	{
		Uint32 *dsti = (Uint32 *)(gpu.imap + ib_off);
		if (element3i)
		{
			if (firstvertex == 0)
				memcpy(dsti, element3i, num_indices * sizeof(Uint32));
			else
			{
#ifdef SDLGPU_USE_NEON
				uint32x4_t vfirst = vdupq_n_u32((Uint32)firstvertex);
				for (i = 0; i + 8 <= (int)num_indices; i += 8)
				{
					vst1q_u32(dsti + i,     vsubq_u32(vld1q_u32((const Uint32 *)(element3i + i)),     vfirst));
					vst1q_u32(dsti + i + 4, vsubq_u32(vld1q_u32((const Uint32 *)(element3i + i + 4)), vfirst));
				}
				for (; i < (int)num_indices; i++)
					dsti[i] = (Uint32)(element3i[i] - firstvertex);
#else
				for (i = 0; i < (int)num_indices; i++)
					dsti[i] = (Uint32)(element3i[i] - firstvertex);
#endif
			}
		}
		else if (element3s)
		{
#ifdef SDLGPU_USE_NEON
			uint32x4_t vfirst = vdupq_n_u32((Uint32)firstvertex);
			for (i = 0; i + 8 <= (int)num_indices; i += 8)
			{
				uint16x8_t s = vld1q_u16(element3s + i);
				vst1q_u32(dsti + i,     vsubq_u32(vmovl_u16(vget_low_u16(s)), vfirst));
				vst1q_u32(dsti + i + 4, vsubq_u32(vmovl_high_u16(s),          vfirst));
			}
			for (; i < (int)num_indices; i++)
				dsti[i] = (Uint32)((int)element3s[i] - firstvertex);
#else
			for (i = 0; i < (int)num_indices; i++)
				dsti[i] = (Uint32)((int)element3s[i] - firstvertex);
#endif
		}
		else
		{
			for (i = 0; i < (int)num_indices; i++)
				dsti[i] = (Uint32)i;
		}
	}
	else
	{
		Uint16 *dsti = (Uint16 *)(gpu.imap + ib_off);
		if (element3s)
		{
			if (firstvertex == 0)
				memcpy(dsti, element3s, num_indices * sizeof(Uint16));
			else
			{
#ifdef SDLGPU_USE_NEON
				uint16x8_t vfirst16 = vdupq_n_u16((Uint16)firstvertex);
				for (i = 0; i + 8 <= (int)num_indices; i += 8)
					vst1q_u16(dsti + i, vsubq_u16(vld1q_u16(element3s + i), vfirst16));
				for (; i < (int)num_indices; i++)
					dsti[i] = (Uint16)((int)element3s[i] - firstvertex);
#else
				for (i = 0; i < (int)num_indices; i++)
					dsti[i] = (Uint16)((int)element3s[i] - firstvertex);
#endif
			}
		}
		else if (element3i)
		{
#ifdef SDLGPU_USE_NEON
			uint32x4_t vfirst = vdupq_n_u32((Uint32)firstvertex);
			for (i = 0; i + 8 <= (int)num_indices; i += 8)
			{
				uint32x4_t lo = vsubq_u32(vld1q_u32((const Uint32 *)(element3i + i)),     vfirst);
				uint32x4_t hi = vsubq_u32(vld1q_u32((const Uint32 *)(element3i + i + 4)), vfirst);
				vst1q_u16(dsti + i, vmovn_high_u32(vmovn_u32(lo), hi));
			}
			for (; i < (int)num_indices; i++)
				dsti[i] = (Uint16)(element3i[i] - firstvertex);
#else
			for (i = 0; i < (int)num_indices; i++)
				dsti[i] = (Uint16)(element3i[i] - firstvertex);
#endif
		}
		else
		{
			for (i = 0; i < (int)num_indices; i++)
				dsti[i] = (Uint16)i;
		}
	}

	cmd = SDLGPU_AllocCmd();
	cmd->type = SDLGPU_CMD_DRAW;
	cmd->vertex_offset = (Sint32)gpu.vbuf_verts_used;
	cmd->first_index = use_index32 ? (ib_off >> 2) : (ib_off >> 1);
	cmd->num_indices = num_indices;
	cmd->use_index32 = use_index32;
	cmd->static_ib = NULL;
	cmd->static_ib_offset = 0;

	gpu.vbuf_verts_used += (Uint32)numvertices;
	gpu.vbuf_used = vb_off + vb_bytes;
	gpu.ibuf_used = ib_off + ib_bytes;

	memset(&cmd->pso_key, 0, sizeof(cmd->pso_key));
	cmd->pso_key.stream_layout = 0;

finish_draw_cmd:
	cmd->vp_x = gpu.vp_x;
	cmd->vp_y = gpu.vp_y;
	cmd->vp_w = gpu.vp_w;
	cmd->vp_h = gpu.vp_h;
	cmd->vp_znear = gpu.vp_znear;
	cmd->vp_zfar = gpu.vp_zfar;
	cmd->scissor_enable = gpu.scissor_enable;
	cmd->sc_x = gpu.sc_x;
	cmd->sc_y = gpu.sc_y;
	cmd->sc_w = gpu.sc_w;
	cmd->sc_h = gpu.sc_h;

	cmd->pso_key.shader = (Uint8)gpu.current_shader;
	cmd->pso_key.blend_enable = (gpu.blend_src != GL_ONE || gpu.blend_dst != GL_ZERO) ? 1 : 0;
	cmd->pso_key.blend_src = SDLGPU_EncodeBlend(gpu.blend_src);
	cmd->pso_key.blend_dst = SDLGPU_EncodeBlend(gpu.blend_dst);
	cmd->pso_key.blend_subtract = gpu.blend_subtract ? 1 : 0;
	cmd->pso_key.depth_test = gpu.depth_test ? 1 : 0;
	cmd->pso_key.depth_write = gpu.depth_write ? 1 : 0;
	cmd->pso_key.depth_func = SDLGPU_EncodeCompare(gpu.depth_func);
	cmd->pso_key.cull_mode = SDLGPU_EncodeCull(gpu.cull_face);
	cmd->pso_key.color_mask = (Uint8)gpu.color_mask;
	cmd->pso_key.poly_offset = gpu.poly_offset_enable ? 1 : 0;

	if (gpu.current_shader == SDLGPU_SHADER_GENERIC)
	{
		memcpy(cmd->u.generic.v.mvp, mvp16f, sizeof(float[16]));
		memcpy(cmd->u.generic.v.texmatrix, sdlgpu_identity16f, sizeof(float[16]));
		cmd->u.generic.f.color_tint[0] = 1.0f;
		cmd->u.generic.f.color_tint[1] = 1.0f;
		cmd->u.generic.f.color_tint[2] = 1.0f;
		cmd->u.generic.f.color_tint[3] = 1.0f;
		cmd->u.generic.f.params[0] = (gpu.generic_tex0 > 0) ? 1.0f : 0.0f;
		cmd->u.generic.f.params[1] = gpu.generic_suppress_alpha ? 1.0f : 0.0f;
		cmd->u.generic.f.params[2] = gpu.alpha_test ? 0.5f : 0.0f;
		cmd->u.generic.f.params[3] = gpu.generic_alpha_mul;
		cmd->tex_slots[0] = (gpu.generic_tex0 > 0) ? gpu.generic_tex0 : gpu.white_texnum;
	}
	else if (gpu.current_shader == SDLGPU_SHADER_SURFACE)
	{
		memcpy(cmd->u.surface.v.mvp, mvp16f, sizeof(float[16]));
		memcpy(cmd->u.surface.v.texmatrix, gpu.surface_params.texmatrix, sizeof(float[16]));
		memcpy(cmd->u.surface.v.model_matrix, gpu.surface_params.modelmatrix, sizeof(float[16]));
		memcpy(cmd->u.surface.v.eye_pos, gpu.surface_params.eye_pos, sizeof(float[4]));
		memcpy(cmd->u.surface.v.fog_params, gpu.surface_params.fog_params, sizeof(float[4]));

		memcpy(cmd->u.surface.f.color_ambient, gpu.surface_params.color_ambient, sizeof(float[4]));
		memcpy(cmd->u.surface.f.color_diffuse, gpu.surface_params.color_diffuse, sizeof(float[4]));
		memcpy(cmd->u.surface.f.color_glow, gpu.surface_params.color_glow, sizeof(float[4]));
		memcpy(cmd->u.surface.f.color_pants, gpu.surface_params.color_pants, sizeof(float[4]));
		memcpy(cmd->u.surface.f.color_shirt, gpu.surface_params.color_shirt, sizeof(float[4]));
		memcpy(cmd->u.surface.f.light_dir_mode, gpu.surface_params.light_dir_mode, sizeof(float[4]));
		memcpy(cmd->u.surface.f.light_color, gpu.surface_params.light_color, sizeof(float[4]));
		memcpy(cmd->u.surface.f.fog_color, gpu.surface_params.fog_color, sizeof(float[4]));
		memcpy(cmd->u.surface.f.spec_params, gpu.surface_params.spec_params, sizeof(float[4]));
		memcpy(cmd->u.surface.f.deluxe_params, gpu.surface_params.deluxe_params, sizeof(float[4]));
		// Opaque depth-writing 3D surfaces write linear view-space depth into HDR alpha for SSAO
		cmd->u.surface.f.deluxe_params[3] = (cmd->pso_key.blend_enable == 0 && cmd->pso_key.depth_write != 0) ? 1.0f : 0.0f;

		cmd->tex_slots[0] = (gpu.surface_params.tex_color > 0)    ? gpu.surface_params.tex_color    : gpu.white_texnum;
		cmd->tex_slots[1] = (gpu.surface_params.tex_lightmap > 0) ? gpu.surface_params.tex_lightmap : gpu.white_texnum;
		cmd->tex_slots[2] = (gpu.surface_params.tex_glow > 0)     ? gpu.surface_params.tex_glow     : gpu.white_texnum;
		cmd->tex_slots[3] = (gpu.surface_params.tex_pants > 0)    ? gpu.surface_params.tex_pants    : gpu.white_texnum;
		cmd->tex_slots[4] = (gpu.surface_params.tex_shirt > 0)    ? gpu.surface_params.tex_shirt    : gpu.white_texnum;
		cmd->tex_slots[5] = (gpu.surface_params.tex_normal > 0)   ? gpu.surface_params.tex_normal   : gpu.white_texnum;
		cmd->tex_slots[6] = (gpu.surface_params.tex_gloss > 0)    ? gpu.surface_params.tex_gloss    : gpu.white_texnum;
		cmd->tex_slots[7] = (gpu.surface_params.tex_deluxe > 0)   ? gpu.surface_params.tex_deluxe   : gpu.white_texnum;
	}
	else
	{
		memcpy(cmd->u.depth.v.mvp, mvp16f, sizeof(float[16]));
	}
}

static SDL_GPUTextureSamplerBinding SDLGPU_ResolveBinding(int texnum)
{
	SDL_GPUTextureSamplerBinding b;
	sdlgpu_texslot_t *slot;
	if (texnum <= 0 || texnum >= MAX_SDLGPU_TEXTURES || !gpu.textures[texnum].used || !gpu.textures[texnum].texture)
		texnum = gpu.white_texnum;
	slot = &gpu.textures[texnum];
	b.texture = slot->texture;
	b.sampler = gpu.samplers[slot->sampler_idx & 7];
	return b;
}

static void SDLGPU_EncodePendingResourceUploads(SDL_GPUCopyPass *cpass)
{
	int i;
	for (i = 0; i < gpu.num_tex_uploads; i++)
	{
		const sdlgpu_tex_upload_t *u = &gpu.tex_uploads[i];
		SDL_GPUTextureTransferInfo src;
		SDL_GPUTextureRegion dst;
		memset(&src, 0, sizeof(src));
		src.transfer_buffer = gpu.upload_transfer;
		src.offset = u->src_offset;
		memset(&dst, 0, sizeof(dst));
		dst.texture = u->texture;
		dst.mip_level = u->mip;
		dst.x = u->x;
		dst.y = u->y;
		dst.w = u->w;
		dst.h = u->h;
		dst.d = 1;
		SDL_UploadToGPUTexture(cpass, &src, &dst, false);
	}
	for (i = 0; i < gpu.num_buf_uploads; i++)
	{
		const sdlgpu_buf_upload_t *u = &gpu.buf_uploads[i];
		SDL_GPUTransferBufferLocation src;
		SDL_GPUBufferRegion dst;
		src.transfer_buffer = gpu.upload_transfer;
		src.offset = u->src_offset;
		dst.buffer = u->buffer;
		dst.offset = u->dst_offset;
		dst.size = u->size;
		SDL_UploadToGPUBuffer(cpass, &src, &dst, false);
	}
	gpu.num_tex_uploads = 0;
	gpu.num_buf_uploads = 0;
	gpu.upload_used = 0;
}

static void SDLGPU_FlushPendingUploads(void)
{
	SDL_GPUCommandBuffer *cmd;
	SDL_GPUCopyPass *cpass;

	if (gpu.upload_map && gpu.upload_transfer)
	{
		SDL_UnmapGPUTransferBuffer(gpu.device, gpu.upload_transfer);
		gpu.upload_map = NULL;
	}
	if (gpu.num_tex_uploads == 0 && gpu.num_buf_uploads == 0)
	{
		gpu.upload_used = 0;
		return;
	}
	cmd = SDL_AcquireGPUCommandBuffer(gpu.device);
	if (!cmd)
	{
		gpu.num_tex_uploads = 0;
		gpu.num_buf_uploads = 0;
		gpu.upload_used = 0;
		return;
	}
	cpass = SDL_BeginGPUCopyPass(cmd);
	if (cpass)
	{
		SDLGPU_EncodePendingResourceUploads(cpass);
		SDL_EndGPUCopyPass(cpass);
	}
	SDL_SubmitGPUCommandBuffer(cmd);
}

static void SDLGPU_UploadPendingBuffers(SDL_GPUCommandBuffer *cmdbuf)
{
	qboolean need_v = (gpu.vbuf_used > gpu.vbuf_uploaded);
	qboolean need_i = (gpu.ibuf_used > gpu.ibuf_uploaded);
	qboolean need_res = (gpu.num_tex_uploads > 0 || gpu.num_buf_uploads > 0);

	if (gpu.vmap)
	{
		SDL_UnmapGPUTransferBuffer(gpu.device, gpu.vtransfer);
		gpu.vmap = NULL;
	}
	if (gpu.imap)
	{
		SDL_UnmapGPUTransferBuffer(gpu.device, gpu.itransfer);
		gpu.imap = NULL;
	}
	if (gpu.upload_map && gpu.upload_transfer)
	{
		SDL_UnmapGPUTransferBuffer(gpu.device, gpu.upload_transfer);
		gpu.upload_map = NULL;
	}

	if (need_v || need_i || need_res)
	{
		SDL_GPUCopyPass *cpass = SDL_BeginGPUCopyPass(cmdbuf);
		SDL_GPUTransferBufferLocation src;
		SDL_GPUBufferRegion dst;

		if (need_res)
			SDLGPU_EncodePendingResourceUploads(cpass);
		if (need_v)
		{
			src.transfer_buffer = gpu.vtransfer;
			src.offset = gpu.vbuf_uploaded;
			dst.buffer = gpu.vbuf;
			dst.offset = gpu.vbuf_uploaded;
			dst.size = gpu.vbuf_used - gpu.vbuf_uploaded;
			SDL_UploadToGPUBuffer(cpass, &src, &dst, gpu.vbuf_uploaded == 0);
			gpu.vbuf_uploaded = gpu.vbuf_used;
		}
		if (need_i)
		{
			src.transfer_buffer = gpu.itransfer;
			src.offset = gpu.ibuf_uploaded;
			dst.buffer = gpu.ibuf;
			dst.offset = gpu.ibuf_uploaded;
			dst.size = gpu.ibuf_used - gpu.ibuf_uploaded;
			SDL_UploadToGPUBuffer(cpass, &src, &dst, gpu.ibuf_uploaded == 0);
			gpu.ibuf_uploaded = gpu.ibuf_used;
		}
		SDL_EndGPUCopyPass(cpass);
	}
}

static void SDLGPU_MulMat4ColMajor(float out[16], const float a[16], const float b[16])
{
	int c, r;
	for (c = 0; c < 4; c++)
	{
		for (r = 0; r < 4; r++)
		{
			out[c * 4 + r] =
				a[0 * 4 + r] * b[c * 4 + 0] +
				a[1 * 4 + r] * b[c * 4 + 1] +
				a[2 * 4 + r] * b[c * 4 + 2] +
				a[3 * 4 + r] * b[c * 4 + 3];
		}
	}
}

static void SDLGPU_RenderShadowCube(SDL_GPUCommandBuffer *cmdbuf)
{
	static const float face_right[6][3] = {
		{ 0.0f,  0.0f, -1.0f}, // +X
		{ 0.0f,  0.0f,  1.0f}, // -X
		{ 1.0f,  0.0f,  0.0f}, // +Y
		{ 1.0f,  0.0f,  0.0f}, // -Y
		{ 1.0f,  0.0f,  0.0f}, // +Z
		{-1.0f,  0.0f,  0.0f}  // -Z
	};
	static const float face_up[6][3] = {
		{ 0.0f,  1.0f,  0.0f}, // +X
		{ 0.0f,  1.0f,  0.0f}, // -X
		{ 0.0f,  0.0f, -1.0f}, // +Y
		{ 0.0f,  0.0f,  1.0f}, // -Y
		{ 0.0f,  1.0f,  0.0f}, // +Z
		{ 0.0f,  1.0f,  0.0f}  // -Z
	};
	static const float face_fwd[6][3] = {
		{ 1.0f,  0.0f,  0.0f}, // +X
		{-1.0f,  0.0f,  0.0f}, // -X
		{ 0.0f,  1.0f,  0.0f}, // +Y
		{ 0.0f, -1.0f,  0.0f}, // -Y
		{ 0.0f,  0.0f,  1.0f}, // +Z
		{ 0.0f,  0.0f, -1.0f}  // -Z
	};
	float lx = gpu.dlights.pos_radius[0][0];
	float ly = gpu.dlights.pos_radius[0][1];
	float lz = gpu.dlights.pos_radius[0][2];
	float lrad = gpu.dlights.pos_radius[0][3];
	float nearz = 4.0f;
	float farz = (lrad > 16.0f) ? lrad : 16.0f;
	float A = farz / (farz - nearz);
	float B = -(farz * nearz) / (farz - nearz);
	SDL_GPUViewport vp;
	SDL_Rect sc;
	int face, i;

	if (!gpu.shadow_cube || !gpu.pso_shadow_dyn || !gpu.pso_shadow_static)
		return;

	memset(&vp, 0, sizeof(vp));
	vp.w = 256.0f;
	vp.h = 256.0f;
	vp.min_depth = 0.0f;
	vp.max_depth = 1.0f;
	sc.x = 0; sc.y = 0; sc.w = 256; sc.h = 256;

	for (face = 0; face < 6; face++)
	{
		SDL_GPUDepthStencilTargetInfo dtarget;
		SDL_GPURenderPass *spass;
		SDL_GPUGraphicsPipeline *bound_pso = NULL;
		SDL_GPUBuffer *bound_vb = NULL;
		Uint32 bound_vb_off = 0;
		SDL_GPUBuffer *bound_ib = NULL;
		Uint32 bound_ib_off = 0;
		int bound_ib_type = -1;
		float vp_mat[16];
		const float *r = face_right[face];
		const float *u = face_up[face];
		const float *f = face_fwd[face];
		float dr = -(r[0] * lx + r[1] * ly + r[2] * lz);
		float du = -(u[0] * lx + u[1] * ly + u[2] * lz);
		float df = -(f[0] * lx + f[1] * ly + f[2] * lz);

		vp_mat[0]  = r[0];     vp_mat[4]  = r[1];     vp_mat[8]  = r[2];     vp_mat[12] = dr;
		vp_mat[1]  = u[0];     vp_mat[5]  = u[1];     vp_mat[9]  = u[2];     vp_mat[13] = du;
		vp_mat[2]  = A * f[0]; vp_mat[6]  = A * f[1]; vp_mat[10] = A * f[2]; vp_mat[14] = A * df + B;
		vp_mat[3]  = f[0];     vp_mat[7]  = f[1];     vp_mat[11] = f[2];     vp_mat[15] = df;

		memset(&dtarget, 0, sizeof(dtarget));
		dtarget.texture = gpu.shadow_cube;
		dtarget.layer = (Uint32)face;
		dtarget.clear_depth = 1.0f;
		dtarget.load_op = SDL_GPU_LOADOP_CLEAR;
		dtarget.store_op = SDL_GPU_STOREOP_STORE;
		dtarget.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
		dtarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

		spass = SDL_BeginGPURenderPass(cmdbuf, NULL, 0, &dtarget);
		if (!spass)
			continue;

		SDL_SetGPUViewport(spass, &vp);
		SDL_SetGPUScissor(spass, &sc);

		for (i = 0; i < gpu.num_cmds; i++)
		{
			sdlgpu_cmd_t *c = &gpu.cmds[i];
			SDL_GPUGraphicsPipeline *want_pso;
			SDL_GPUBuffer *want_vb;
			Uint32 want_vb_off;
			SDL_GPUBuffer *want_ib;
			Uint32 want_ib_off;
			int ib_type;
			float mvp[16];

			if (c->type == SDLGPU_CMD_POSTPROCESS)
				break;
			if (c->type != SDLGPU_CMD_DRAW || c->pso_key.shader != SDLGPU_SHADER_SURFACE)
				continue;
			if (c->pso_key.blend_enable != 0 || c->pso_key.depth_write == 0)
				continue;

			want_pso = (c->pso_key.stream_layout == 0) ? gpu.pso_shadow_dyn : gpu.pso_shadow_static;
			if (want_pso != bound_pso)
			{
				SDL_BindGPUGraphicsPipeline(spass, want_pso);
				bound_pso = want_pso;
			}

			want_vb = (c->pso_key.stream_layout == 0) ? gpu.vbuf : c->static_vbs[0];
			want_vb_off = (c->pso_key.stream_layout == 0) ? 0u : c->static_vb_offsets[0];
			if (want_vb != bound_vb || want_vb_off != bound_vb_off)
			{
				SDL_GPUBufferBinding vbind;
				vbind.buffer = want_vb;
				vbind.offset = want_vb_off;
				SDL_BindGPUVertexBuffers(spass, 0, &vbind, 1);
				bound_vb = want_vb;
				bound_vb_off = want_vb_off;
			}

			want_ib = c->static_ib ? c->static_ib : gpu.ibuf;
			want_ib_off = c->static_ib ? c->static_ib_offset : 0u;
			ib_type = c->use_index32 ? 1 : 0;
			if (want_ib != bound_ib || want_ib_off != bound_ib_off || ib_type != bound_ib_type)
			{
				SDL_GPUBufferBinding ibind;
				ibind.buffer = want_ib;
				ibind.offset = want_ib_off;
				SDL_BindGPUIndexBuffer(spass, &ibind, ib_type ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
				bound_ib = want_ib;
				bound_ib_off = want_ib_off;
				bound_ib_type = ib_type;
			}

			SDLGPU_MulMat4ColMajor(mvp, vp_mat, c->u.surface.v.model_matrix);
			SDL_PushGPUVertexUniformData(cmdbuf, 0, mvp, sizeof(mvp));
			SDL_DrawGPUIndexedPrimitives(spass, c->num_indices, 1, c->first_index, c->vertex_offset, 0);
		}

		SDL_EndGPURenderPass(spass);
	}

	gpu.dlights.shadow_meta[1] = 1.0f;
	gpu.dlights.shadow_meta[2] = nearz;
	gpu.dlights.shadow_meta[3] = farz;
}

static void SDLGPU_ReplayCommands(SDL_GPUCommandBuffer *cmdbuf, SDL_GPUTexture *color_target, SDL_GPUTexture *depth_target, Uint32 target_w, Uint32 target_h, float scale_x, float scale_y)
{
	SDL_GPURenderPass *pass = NULL;
	SDL_GPUGraphicsPipeline *bound_pso = NULL;
	sdlgpu_pso_key_t last_pso_key;
	qboolean last_pso_valid = false;
	qboolean pass_has_drawn = false;
	qboolean need_color_clear = true;
	qboolean need_depth_clear = true;
	qboolean has_postprocess = false;
	qboolean in_hdr_3d = false;
	qboolean scene_snap_taken = false;
	qboolean did_composite = false;
	qboolean dlights_pushed = false;
	float pending_clear_color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
	float pending_clear_depth = 1.0f;
	Uint8 pending_clear_stencil = 0;
	qboolean vp_valid = false;
	SDL_GPUViewport last_vp;
	qboolean sc_valid = false;
	SDL_Rect last_sc;
	int bound_vb_mode = -1; // 0 = dynamic 1-slot, 1 = static 5-slot
	SDL_GPUBuffer *bound_static_vbs[5] = {NULL, NULL, NULL, NULL, NULL};
	Uint32 bound_static_vb_offs[5] = {0, 0, 0, 0, 0};
	SDL_GPUBuffer *bound_ib = NULL;
	Uint32 bound_ib_off = 0;
	int bound_ib_type = -1; // 0 = 16-bit, 1 = 32-bit
	int bound_tex_count = 0;
	int bound_tex[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
	int i;

	memset(&last_vp, 0, sizeof(last_vp));
	memset(&last_sc, 0, sizeof(last_sc));

	for (i = 0; i < gpu.num_cmds; i++)
	{
		if (gpu.cmds[i].type == SDLGPU_CMD_POSTPROCESS)
		{
			has_postprocess = true;
			break;
		}
	}
	if (has_postprocess && SDLGPU_EnsureHDRTargets(target_w, target_h))
		in_hdr_3d = true;

	gpu.dlights.shadow_meta[1] = 0.0f;
	if (in_hdr_3d && r_sdlgpu_dlight_shadows.integer && gpu.dlights.meta[0] >= 1.0f)
		SDLGPU_RenderShadowCube(cmdbuf);

	for (i = 0; i < gpu.num_cmds; i++)
	{
		sdlgpu_cmd_t *c = &gpu.cmds[i];
		if (c->type == SDLGPU_CMD_POSTPROCESS)
		{
			qboolean bloom_on;
			qboolean ssao_on;
			SDL_GPUColorTargetInfo pctarget;
			SDL_GPUViewport pvp;
			SDL_Rect psc;
			SDL_GPUTextureSamplerBinding pbinds[3];
			float pu[4];
			float pu8[8];

			if (!in_hdr_3d)
				continue;

			if (pass)
			{
				SDL_EndGPURenderPass(pass);
				pass = NULL;
			}
			else if (need_color_clear)
			{
				SDL_GPUColorTargetInfo cclear;
				memset(&cclear, 0, sizeof(cclear));
				if (gpu.hdr_alloc_samples != SDL_GPU_SAMPLECOUNT_1)
				{
					cclear.texture = gpu.hdr_msaa_tex;
					cclear.resolve_texture = gpu.hdr_resolve_tex;
					cclear.store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE;
				}
				else
				{
					cclear.texture = gpu.hdr_resolve_tex;
					cclear.store_op = SDL_GPU_STOREOP_STORE;
				}
				cclear.clear_color.r = pending_clear_color[0];
				cclear.clear_color.g = pending_clear_color[1];
				cclear.clear_color.b = pending_clear_color[2];
				cclear.clear_color.a = pending_clear_color[3];
				cclear.load_op = SDL_GPU_LOADOP_CLEAR;
				pass = SDL_BeginGPURenderPass(cmdbuf, &cclear, 1, NULL);
				if (pass)
				{
					SDL_EndGPURenderPass(pass);
					pass = NULL;
				}
			}

			bloom_on = (r_sdlgpu_bloom.integer != 0 &&
				r_sdlgpu_bloom_intensity.value > 0.0f &&
				gpu.pso_bloom_bright != NULL &&
				gpu.pso_bloom_blur != NULL);

			if (bloom_on)
			{
				SDL_GPURenderPass *bpass;

				memset(&pvp, 0, sizeof(pvp));
				pvp.x = 0.0f;
				pvp.y = 0.0f;
				pvp.w = (float)gpu.bloom_width;
				pvp.h = (float)gpu.bloom_height;
				pvp.min_depth = 0.0f;
				pvp.max_depth = 1.0f;
				psc.x = 0; psc.y = 0;
				psc.w = (int)gpu.bloom_width;
				psc.h = (int)gpu.bloom_height;

				// 1. Bright-pass + 4x downsample (hdr_resolve_tex -> bloom_tex[0])
				memset(&pctarget, 0, sizeof(pctarget));
				pctarget.texture = gpu.bloom_tex[0];
				pctarget.load_op = SDL_GPU_LOADOP_DONT_CARE;
				pctarget.store_op = SDL_GPU_STOREOP_STORE;
				bpass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (bpass)
				{
					SDL_BindGPUGraphicsPipeline(bpass, gpu.pso_bloom_bright);
					SDL_SetGPUViewport(bpass, &pvp);
					SDL_SetGPUScissor(bpass, &psc);
					pbinds[0].texture = gpu.hdr_resolve_tex;
					pbinds[0].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(bpass, 0, &pbinds[0], 1);
					pu[0] = 1.0f / (float)target_w;
					pu[1] = 1.0f / (float)target_h;
					pu[2] = r_sdlgpu_bloom_threshold.value;
					pu[3] = 0.25f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu, sizeof(pu));
					SDL_DrawGPUPrimitives(bpass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(bpass);
				}

				// 2. Horizontal Gaussian blur (bloom_tex[0] -> bloom_tex[1])
				pctarget.texture = gpu.bloom_tex[1];
				bpass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (bpass)
				{
					SDL_BindGPUGraphicsPipeline(bpass, gpu.pso_bloom_blur);
					SDL_SetGPUViewport(bpass, &pvp);
					SDL_SetGPUScissor(bpass, &psc);
					pbinds[0].texture = gpu.bloom_tex[0];
					pbinds[0].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(bpass, 0, &pbinds[0], 1);
					pu[0] = 1.0f / (float)gpu.bloom_width;
					pu[1] = 0.0f;
					pu[2] = 0.0f;
					pu[3] = 0.0f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu, sizeof(pu));
					SDL_DrawGPUPrimitives(bpass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(bpass);
				}

				// 3. Vertical Gaussian blur (bloom_tex[1] -> bloom_tex[0])
				pctarget.texture = gpu.bloom_tex[0];
				bpass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (bpass)
				{
					SDL_BindGPUGraphicsPipeline(bpass, gpu.pso_bloom_blur);
					SDL_SetGPUViewport(bpass, &pvp);
					SDL_SetGPUScissor(bpass, &psc);
					pbinds[0].texture = gpu.bloom_tex[1];
					pbinds[0].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(bpass, 0, &pbinds[0], 1);
					pu[0] = 0.0f;
					pu[1] = 1.0f / (float)gpu.bloom_height;
					pu[2] = 0.0f;
					pu[3] = 0.0f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu, sizeof(pu));
					SDL_DrawGPUPrimitives(bpass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(bpass);
				}
			}

			// 3b. Half-res Screen-Space Ambient Occlusion + Bilateral Depth-Aware Blur
			ssao_on = (r_sdlgpu_ssao.integer != 0 &&
				r_sdlgpu_ssao_intensity.value > 0.001f &&
				gpu.pso_ssao != NULL && gpu.pso_ssao_blur != NULL &&
				gpu.ssao_tex[0] != NULL && gpu.ssao_tex[1] != NULL);
			if (ssao_on)
			{
				SDL_GPURenderPass *spass;

				memset(&pvp, 0, sizeof(pvp));
				pvp.x = 0.0f;
				pvp.y = 0.0f;
				pvp.w = (float)gpu.ssao_width;
				pvp.h = (float)gpu.ssao_height;
				pvp.min_depth = 0.0f;
				pvp.max_depth = 1.0f;
				psc.x = 0; psc.y = 0;
				psc.w = (int)gpu.ssao_width;
				psc.h = (int)gpu.ssao_height;

				// Raw 8-tap spiral SSAO (hdr_resolve_tex.a -> ssao_tex[0])
				memset(&pctarget, 0, sizeof(pctarget));
				pctarget.texture = gpu.ssao_tex[0];
				pctarget.load_op = SDL_GPU_LOADOP_DONT_CARE;
				pctarget.store_op = SDL_GPU_STOREOP_STORE;
				spass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (spass)
				{
					SDL_BindGPUGraphicsPipeline(spass, gpu.pso_ssao);
					SDL_SetGPUViewport(spass, &pvp);
					SDL_SetGPUScissor(spass, &psc);
					pbinds[0].texture = gpu.hdr_resolve_tex;
					pbinds[0].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(spass, 0, &pbinds[0], 1);
					pu[0] = (float)target_w / (float)(target_h > 0 ? target_h : 1);
					pu[1] = r_sdlgpu_ssao_intensity.value;
					pu[2] = r_sdlgpu_ssao_radius.value * 48.0f;
					pu[3] = 0.0f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu, sizeof(pu));
					SDL_DrawGPUPrimitives(spass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(spass);
				}

				// Edge-aware separable H bilateral blur (ssao_tex[0] + hdr_resolve_tex.a -> ssao_tex[1])
				pctarget.texture = gpu.ssao_tex[1];
				spass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (spass)
				{
					SDL_BindGPUGraphicsPipeline(spass, gpu.pso_ssao_blur);
					SDL_SetGPUViewport(spass, &pvp);
					SDL_SetGPUScissor(spass, &psc);
					pbinds[0].texture = gpu.ssao_tex[0];
					pbinds[0].sampler = gpu.samplers[3];
					pbinds[1].texture = gpu.hdr_resolve_tex;
					pbinds[1].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(spass, 0, pbinds, 2);
					pu[0] = 1.0f / (float)gpu.ssao_width;
					pu[1] = 0.0f;
					pu[2] = 0.0f;
					pu[3] = 0.0f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu, sizeof(pu));
					SDL_DrawGPUPrimitives(spass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(spass);
				}

				// Edge-aware separable V bilateral blur (ssao_tex[1] + hdr_resolve_tex.a -> ssao_tex[0])
				pctarget.texture = gpu.ssao_tex[0];
				spass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (spass)
				{
					SDL_BindGPUGraphicsPipeline(spass, gpu.pso_ssao_blur);
					SDL_SetGPUViewport(spass, &pvp);
					SDL_SetGPUScissor(spass, &psc);
					pbinds[0].texture = gpu.ssao_tex[1];
					pbinds[0].sampler = gpu.samplers[3];
					pbinds[1].texture = gpu.hdr_resolve_tex;
					pbinds[1].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(spass, 0, pbinds, 2);
					pu[0] = 0.0f;
					pu[1] = 1.0f / (float)gpu.ssao_height;
					pu[2] = 0.0f;
					pu[3] = 0.0f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu, sizeof(pu));
					SDL_DrawGPUPrimitives(spass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(spass);
				}
			}

			// 4. Composite HDR scene + SSAO + CAS Sharpening + Bloom + PBR Neutral Tonemapping -> swapchain color_target
			memset(&pctarget, 0, sizeof(pctarget));
			pctarget.texture = color_target;
			pctarget.load_op = SDL_GPU_LOADOP_DONT_CARE;
			pctarget.store_op = SDL_GPU_STOREOP_STORE;
			{
				SDL_GPURenderPass *cpass = SDL_BeginGPURenderPass(cmdbuf, &pctarget, 1, NULL);
				if (cpass)
				{
					memset(&pvp, 0, sizeof(pvp));
					pvp.x = 0.0f;
					pvp.y = 0.0f;
					pvp.w = (float)target_w;
					pvp.h = (float)target_h;
					pvp.min_depth = 0.0f;
					pvp.max_depth = 1.0f;
					psc.x = 0; psc.y = 0;
					psc.w = (int)target_w;
					psc.h = (int)target_h;
					SDL_BindGPUGraphicsPipeline(cpass, gpu.pso_composite);
					SDL_SetGPUViewport(cpass, &pvp);
					SDL_SetGPUScissor(cpass, &psc);
					pbinds[0].texture = gpu.hdr_resolve_tex;
					pbinds[0].sampler = gpu.samplers[3];
					pbinds[1].texture = gpu.bloom_tex[0];
					pbinds[1].sampler = gpu.samplers[3];
					pbinds[2].texture = gpu.ssao_tex[0];
					pbinds[2].sampler = gpu.samplers[3];
					SDL_BindGPUFragmentSamplers(cpass, 0, pbinds, 3);
					pu8[0] = bloom_on ? r_sdlgpu_bloom_intensity.value : 0.0f;
					pu8[1] = r_sdlgpu_tonemap.integer ? 1.0f : 0.0f;
					pu8[2] = 1.0f;
					pu8[3] = r_sdlgpu_sharpen.value;
					pu8[4] = 1.0f / (float)(target_w > 0 ? target_w : 1);
					pu8[5] = 1.0f / (float)(target_h > 0 ? target_h : 1);
					pu8[6] = ssao_on ? 1.0f : 0.0f;
					pu8[7] = 0.0f;
					SDL_PushGPUFragmentUniformData(cmdbuf, 0, pu8, sizeof(pu8));
					SDL_DrawGPUPrimitives(cpass, 3, 1, 0, 0);
					SDL_EndGPURenderPass(cpass);
				}
			}

			in_hdr_3d = false;
			did_composite = true;
			bound_pso = NULL;
			pass_has_drawn = false;
			need_color_clear = false;
			need_depth_clear = true;
			vp_valid = false;
			sc_valid = false;
			bound_vb_mode = -1;
			bound_ib = NULL;
			bound_ib_type = -1;
			bound_tex_count = 0;
			continue;
		}

		if (c->type == SDLGPU_CMD_CLEAR)
		{
			if (pass && pass_has_drawn)
			{
				SDL_EndGPURenderPass(pass);
				pass = NULL;
				bound_pso = NULL;
				pass_has_drawn = false;
				need_color_clear = false;
				need_depth_clear = false;
				vp_valid = false;
				sc_valid = false;
				bound_vb_mode = -1;
				bound_ib = NULL;
				bound_ib_type = -1;
				bound_tex_count = 0;
			}
			if (c->clear_mask & GL_COLOR_BUFFER_BIT)
			{
				need_color_clear = true;
				pending_clear_color[0] = c->clear_color[0];
				pending_clear_color[1] = c->clear_color[1];
				pending_clear_color[2] = c->clear_color[2];
				pending_clear_color[3] = c->clear_color[3];
			}
			if (c->clear_mask & (GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT))
			{
				need_depth_clear = true;
				pending_clear_depth = c->clear_depth;
				pending_clear_stencil = (Uint8)c->clear_stencil;
			}
			continue;
		}

		// Snapshot opaque HDR scene color + linear depth once before first transparent 3D draw
		// (powers depth-faded soft particles and real-time screen-space water reflections)
		if (in_hdr_3d && !scene_snap_taken && pass && pass_has_drawn &&
			c->pso_key.blend_enable && !c->pso_key.depth_write &&
			gpu.scene_snap_tex && gpu.hdr_resolve_tex &&
			(r_sdlgpu_softparticles.integer || r_sdlgpu_ssr.integer))
		{
			SDL_GPUCopyPass *cpass;
			SDL_GPUTextureLocation src_loc, dst_loc;

			SDL_EndGPURenderPass(pass);
			pass = NULL;
			bound_pso = NULL;
			last_pso_valid = false;
			pass_has_drawn = false;
			need_color_clear = false;
			need_depth_clear = false;
			vp_valid = false;
			sc_valid = false;
			bound_vb_mode = -1;
			bound_ib = NULL;
			bound_ib_type = -1;
			bound_tex_count = 0;
			dlights_pushed = false;

			cpass = SDL_BeginGPUCopyPass(cmdbuf);
			if (cpass)
			{
				memset(&src_loc, 0, sizeof(src_loc));
				memset(&dst_loc, 0, sizeof(dst_loc));
				src_loc.texture = gpu.hdr_resolve_tex;
				dst_loc.texture = gpu.scene_snap_tex;
				SDL_CopyGPUTextureToTexture(cpass, &src_loc, &dst_loc, gpu.hdr_width, gpu.hdr_height, 1, false);
				SDL_EndGPUCopyPass(cpass);
				scene_snap_taken = true;
			}
		}

		if (!pass)
		{
			SDL_GPUColorTargetInfo ctarget;
			SDL_GPUDepthStencilTargetInfo dtarget;

			memset(&ctarget, 0, sizeof(ctarget));
			if (in_hdr_3d)
			{
				if (gpu.hdr_alloc_samples != SDL_GPU_SAMPLECOUNT_1)
				{
					ctarget.texture = gpu.hdr_msaa_tex;
					ctarget.resolve_texture = gpu.hdr_resolve_tex;
					ctarget.store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE;
				}
				else
				{
					ctarget.texture = gpu.hdr_resolve_tex;
					ctarget.store_op = SDL_GPU_STOREOP_STORE;
				}
			}
			else
			{
				ctarget.texture = color_target;
				ctarget.store_op = SDL_GPU_STOREOP_STORE;
			}
			ctarget.clear_color.r = pending_clear_color[0];
			ctarget.clear_color.g = pending_clear_color[1];
			ctarget.clear_color.b = pending_clear_color[2];
			ctarget.clear_color.a = in_hdr_3d ? 60000.0f : pending_clear_color[3];
			ctarget.load_op = need_color_clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;

			memset(&dtarget, 0, sizeof(dtarget));
			dtarget.texture = in_hdr_3d ? gpu.hdr_depth_tex : depth_target;
			dtarget.clear_depth = pending_clear_depth;
			dtarget.clear_stencil = pending_clear_stencil;
			dtarget.load_op = need_depth_clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
			dtarget.store_op = SDL_GPU_STOREOP_STORE;
			dtarget.stencil_load_op = need_depth_clear ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
			dtarget.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;

			pass = SDL_BeginGPURenderPass(cmdbuf, &ctarget, 1, &dtarget);
			bound_pso = NULL;
			last_pso_valid = false;
			dlights_pushed = false;
			need_color_clear = false;
			need_depth_clear = false;
			vp_valid = false;
			sc_valid = false;
			bound_vb_mode = -1;
			bound_ib = NULL;
			bound_ib_type = -1;
			bound_tex_count = 0;
		}

		{
			sdlgpu_pso_key_t pso_key = c->pso_key;
			SDL_GPUGraphicsPipeline *pso;
			SDL_GPUViewport vp;
			SDL_Rect sc;
			int ib_type = c->use_index32 ? 1 : 0;
			SDL_GPUBuffer *want_ib = c->static_ib ? c->static_ib : gpu.ibuf;
			Uint32 want_ib_off = c->static_ib ? c->static_ib_offset : 0;

			pso_key.target_mode = in_hdr_3d ? 1 : 0;
			if (last_pso_valid && bound_pso && memcmp(&pso_key, &last_pso_key, sizeof(pso_key)) == 0)
			{
				pso = bound_pso;
			}
			else
			{
				pso = SDLGPU_GetOrCreatePSO(&pso_key);
				if (!pso)
					continue;
				if (pso != bound_pso)
				{
					SDL_BindGPUGraphicsPipeline(pass, pso);
					bound_pso = pso;
				}
				last_pso_key = pso_key;
				last_pso_valid = true;
			}

			// Convert GL bottom-left viewport to SDL_GPU top-left viewport
			vp.x = (float)c->vp_x * scale_x;
			vp.y = (float)target_h - (float)(c->vp_y + c->vp_h) * scale_y;
			vp.w = (float)c->vp_w * scale_x;
			vp.h = (float)c->vp_h * scale_y;
			vp.min_depth = c->vp_znear;
			vp.max_depth = c->vp_zfar;
			if (!vp_valid || memcmp(&vp, &last_vp, sizeof(vp)) != 0)
			{
				SDL_SetGPUViewport(pass, &vp);
				last_vp = vp;
				vp_valid = true;
			}

			if (c->scissor_enable)
			{
				sc.x = (int)((float)c->sc_x * scale_x);
				sc.y = (int)target_h - (int)((float)(c->sc_y + c->sc_h) * scale_y);
				sc.w = (int)((float)c->sc_w * scale_x);
				sc.h = (int)((float)c->sc_h * scale_y);
				if (sc.x < 0) { sc.w += sc.x; sc.x = 0; }
				if (sc.y < 0) { sc.h += sc.y; sc.y = 0; }
				if (sc.w < 0) sc.w = 0;
				if (sc.h < 0) sc.h = 0;
			}
			else
			{
				sc.x = 0; sc.y = 0; sc.w = (int)target_w; sc.h = (int)target_h;
			}
			if (!sc_valid || sc.x != last_sc.x || sc.y != last_sc.y || sc.w != last_sc.w || sc.h != last_sc.h)
			{
				SDL_SetGPUScissor(pass, &sc);
				last_sc = sc;
				sc_valid = true;
			}

			if (c->pso_key.stream_layout == 0)
			{
				if (bound_vb_mode != 0)
				{
					SDL_GPUBufferBinding vbind;
					vbind.buffer = gpu.vbuf;
					vbind.offset = 0;
					SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
					bound_vb_mode = 0;
				}
			}
			else
			{
				if (bound_vb_mode != 1 ||
					memcmp(bound_static_vbs, c->static_vbs, sizeof(bound_static_vbs)) != 0 ||
					memcmp(bound_static_vb_offs, c->static_vb_offsets, sizeof(bound_static_vb_offs)) != 0)
				{
					SDL_GPUBufferBinding vbinds[5];
					int k;
					for (k = 0; k < 5; k++)
					{
						vbinds[k].buffer = c->static_vbs[k];
						vbinds[k].offset = c->static_vb_offsets[k];
					}
					SDL_BindGPUVertexBuffers(pass, 0, vbinds, 5);
					memcpy(bound_static_vbs, c->static_vbs, sizeof(bound_static_vbs));
					memcpy(bound_static_vb_offs, c->static_vb_offsets, sizeof(bound_static_vb_offs));
					bound_vb_mode = 1;
				}
			}

			if (want_ib != bound_ib || want_ib_off != bound_ib_off || ib_type != bound_ib_type)
			{
				SDL_GPUBufferBinding ibind;
				ibind.buffer = want_ib;
				ibind.offset = want_ib_off;
				SDL_BindGPUIndexBuffer(pass, &ibind, ib_type ? SDL_GPU_INDEXELEMENTSIZE_32BIT : SDL_GPU_INDEXELEMENTSIZE_16BIT);
				bound_ib = want_ib;
				bound_ib_off = want_ib_off;
				bound_ib_type = ib_type;
			}

			if (c->pso_key.shader == SDLGPU_SHADER_GENERIC)
			{
				if (in_hdr_3d && scene_snap_taken && c->pso_key.blend_enable && !c->pso_key.depth_write &&
					r_sdlgpu_softparticles.integer && r_sdlgpu_softparticles_scale.value > 0.0f)
				{
					c->u.generic.f.soft_params[0] = r_sdlgpu_softparticles_scale.value;
					c->u.generic.f.soft_params[1] = 1.0f / (float)target_w;
					c->u.generic.f.soft_params[2] = 1.0f / (float)target_h;
					c->u.generic.f.soft_params[3] = (c->pso_key.blend_src == SDL_GPU_BLENDFACTOR_ONE &&
						c->pso_key.blend_dst == SDL_GPU_BLENDFACTOR_ONE) ? 1.0f : 0.0f;
				}
				else
				{
					c->u.generic.f.soft_params[0] = 0.0f;
					c->u.generic.f.soft_params[1] = 0.0f;
					c->u.generic.f.soft_params[2] = 0.0f;
					c->u.generic.f.soft_params[3] = 0.0f;
				}
				SDL_PushGPUVertexUniformData(cmdbuf, 0, &c->u.generic.v, sizeof(c->u.generic.v));
				SDL_PushGPUFragmentUniformData(cmdbuf, 0, &c->u.generic.f, sizeof(c->u.generic.f));
				if (bound_tex_count != 2 || bound_tex[0] != c->tex_slots[0])
				{
					SDL_GPUTextureSamplerBinding binds2[2];
					binds2[0] = SDLGPU_ResolveBinding(c->tex_slots[0]);
					binds2[1].texture = (scene_snap_taken && gpu.scene_snap_tex) ? gpu.scene_snap_tex : gpu.textures[gpu.white_texnum].texture;
					binds2[1].sampler = gpu.samplers[2]; // nearest + clamp for linear depth
					SDL_BindGPUFragmentSamplers(pass, 0, binds2, 2);
					bound_tex_count = 2;
					bound_tex[0] = c->tex_slots[0];
				}
			}
			else if (c->pso_key.shader == SDLGPU_SHADER_SURFACE)
			{
				if (in_hdr_3d && scene_snap_taken && r_sdlgpu_ssr.integer && r_sdlgpu_ssr_intensity.value > 0.0f)
				{
					c->u.surface.f.ssr_params[0] = bound(0.0f, r_sdlgpu_ssr_intensity.value, 1.0f);
					c->u.surface.f.ssr_params[1] = 1.0f / (float)target_w;
					c->u.surface.f.ssr_params[2] = 1.0f / (float)target_h;
					c->u.surface.f.ssr_params[3] = 0.0f;
				}
				else
				{
					c->u.surface.f.ssr_params[0] = 0.0f;
					c->u.surface.f.ssr_params[1] = 0.0f;
					c->u.surface.f.ssr_params[2] = 0.0f;
					c->u.surface.f.ssr_params[3] = 0.0f;
				}
				SDL_PushGPUVertexUniformData(cmdbuf, 0, &c->u.surface.v, sizeof(c->u.surface.v));
				SDL_PushGPUFragmentUniformData(cmdbuf, 0, &c->u.surface.f, sizeof(c->u.surface.f));
				if (!dlights_pushed)
				{
					SDL_PushGPUFragmentUniformData(cmdbuf, 1, &gpu.dlights, sizeof(gpu.dlights));
					dlights_pushed = true;
				}
				if (bound_tex_count != 10 ||
					bound_tex[0] != c->tex_slots[0] ||
					bound_tex[1] != c->tex_slots[1] ||
					bound_tex[2] != c->tex_slots[2] ||
					bound_tex[3] != c->tex_slots[3] ||
					bound_tex[4] != c->tex_slots[4] ||
					bound_tex[5] != c->tex_slots[5] ||
					bound_tex[6] != c->tex_slots[6] ||
					bound_tex[7] != c->tex_slots[7])
				{
					SDL_GPUTextureSamplerBinding binds[10];
					int k;
					for (k = 0; k < 8; k++)
					{
						binds[k] = SDLGPU_ResolveBinding(c->tex_slots[k]);
						bound_tex[k] = c->tex_slots[k];
					}
					binds[8].texture = gpu.shadow_cube ? gpu.shadow_cube : gpu.textures[gpu.white_texnum].texture;
					binds[8].sampler = gpu.samplers[2]; // nearest + clamp for D32_FLOAT depth cube
					binds[9].texture = (scene_snap_taken && gpu.scene_snap_tex) ? gpu.scene_snap_tex : gpu.textures[gpu.white_texnum].texture;
					binds[9].sampler = gpu.samplers[0]; // linear + clamp for smooth SSR
					SDL_BindGPUFragmentSamplers(pass, 0, binds, 10);
					bound_tex_count = 10;
				}
			}
			else
			{
				SDL_PushGPUVertexUniformData(cmdbuf, 0, &c->u.depth.v, sizeof(c->u.depth.v));
			}

			SDL_DrawGPUIndexedPrimitives(pass, c->num_indices, 1, c->first_index, c->vertex_offset, 0);
			pass_has_drawn = true;
		}
	}

	if (!pass && !did_composite)
	{
		SDL_GPUColorTargetInfo ctarget;
		memset(&ctarget, 0, sizeof(ctarget));
		ctarget.texture = color_target;
		ctarget.clear_color.r = pending_clear_color[0];
		ctarget.clear_color.g = pending_clear_color[1];
		ctarget.clear_color.b = pending_clear_color[2];
		ctarget.clear_color.a = pending_clear_color[3];
		ctarget.load_op = SDL_GPU_LOADOP_CLEAR;
		ctarget.store_op = SDL_GPU_STOREOP_STORE;
		pass = SDL_BeginGPURenderPass(cmdbuf, &ctarget, 1, NULL);
	}

	if (pass)
		SDL_EndGPURenderPass(pass);
}

void SDLGPU_EndFrameAndPresent(void)
{
	SDL_GPUCommandBuffer *cmdbuf;
	SDL_GPUTexture *swapchain = NULL;
	Uint32 sw_w = 0, sw_h = 0;
	float scale_x = 1.0f, scale_y = 1.0f;
	qboolean prof = (r_sdlgpu_profile.integer != 0);
	double t0 = 0.0, t1 = 0.0, t2 = 0.0, t3 = 0.0, t4 = 0.0;
	static double prof_last_print = 0.0;
	static double prof_acq = 0.0, prof_up = 0.0, prof_rep = 0.0, prof_sub = 0.0;
	static int prof_frames = 0, prof_cmds = 0;
	static Uint64 prof_vbytes = 0, prof_ibytes = 0;

	if (!gpu.initialized)
		return;

	if (vid_sdlgpu_presentmode.integer != gpu.last_presentmode ||
		vid_sdlgpu_maxframes.integer != gpu.last_maxframes)
		SDLGPU_SetVSync(gpu.vsync);

	if (prof)
		t0 = Sys_DirtyTime();

	cmdbuf = SDL_AcquireGPUCommandBuffer(gpu.device);
	if (!cmdbuf)
	{
		SDLGPU_BeginFrame();
		return;
	}

	if (!SDL_WaitAndAcquireGPUSwapchainTexture(cmdbuf, gpu.window, &swapchain, &sw_w, &sw_h) || !swapchain)
	{
		SDL_SubmitGPUCommandBuffer(cmdbuf);
		SDLGPU_BeginFrame();
		return;
	}

	if (prof)
		t1 = Sys_DirtyTime();

	if (!SDLGPU_EnsureDepthTexture(sw_w, sw_h))
	{
		SDL_SubmitGPUCommandBuffer(cmdbuf);
		SDLGPU_BeginFrame();
		return;
	}

	if (gpu.window_width > 0 && gpu.window_height > 0)
	{
		scale_x = (float)sw_w / (float)gpu.window_width;
		scale_y = (float)sw_h / (float)gpu.window_height;
	}

	SDLGPU_UploadPendingBuffers(cmdbuf);
	if (prof)
		t2 = Sys_DirtyTime();

	SDLGPU_ReplayCommands(cmdbuf, swapchain, gpu.depth_texture, sw_w, sw_h, scale_x, scale_y);
	if (prof)
		t3 = Sys_DirtyTime();

	SDL_SubmitGPUCommandBuffer(cmdbuf);
	if (prof)
	{
		t4 = Sys_DirtyTime();
		prof_acq += (t1 - t0);
		prof_up  += (t2 - t1);
		prof_rep += (t3 - t2);
		prof_sub += (t4 - t3);
		prof_frames++;
		prof_cmds += gpu.num_cmds;
		prof_vbytes += gpu.vbuf_used;
		prof_ibytes += gpu.ibuf_used;
		if (prof_last_print == 0.0)
			prof_last_print = t4;
		else if (t4 - prof_last_print >= 1.0 && prof_frames > 0)
		{
			double dt = t4 - prof_last_print;
			double inv = 1000.0 / (double)prof_frames;
			Con_Printf("SDLGPU prof: %.1f fps | acq=%.2fms up=%.2fms rep=%.2fms sub=%.2fms | cmds/f=%d vb=%.0fKB ib=%.0fKB psos=%d %ux%u\n",
				(double)prof_frames / dt,
				prof_acq * inv, prof_up * inv, prof_rep * inv, prof_sub * inv,
				prof_cmds / prof_frames,
				(double)prof_vbytes / (1024.0 * prof_frames),
				(double)prof_ibytes / (1024.0 * prof_frames),
				gpu.num_psos, sw_w, sw_h);
			prof_acq = prof_up = prof_rep = prof_sub = 0.0;
			prof_frames = 0;
			prof_cmds = 0;
			prof_vbytes = 0;
			prof_ibytes = 0;
			prof_last_print = t4;
		}
	}
	gpu.frame_presented = true;
}

void SDLGPU_Flush(void)
{
	if (gpu.device)
	{
		if (gpu.num_tex_uploads > 0 || gpu.num_buf_uploads > 0)
			SDLGPU_FlushPendingUploads();
		SDL_WaitForGPUIdle(gpu.device);
	}
}

void SDLGPU_ReadPixelsBGRA(int x, int y, int width, int height, unsigned char *outpixels)
{
	SDL_GPUTextureCreateInfo tinfo;
	SDL_GPUTexture *color_tex = NULL;
	SDL_GPUTexture *depth_tex = NULL;
	SDL_GPUTransferBufferCreateInfo tbinfo;
	SDL_GPUTransferBuffer *dl_buf = NULL;
	SDL_GPUCommandBuffer *cmdbuf = NULL;
	SDL_GPUFence *fence = NULL;
	Uint32 target_w, target_h;
	float scale_x = 1.0f, scale_y = 1.0f;
	size_t row_bytes;
	int row;

	if (!outpixels || width <= 0 || height <= 0)
		return;
	memset(outpixels, 0, (size_t)width * (size_t)height * 4);

	if (!gpu.initialized || !gpu.device)
		return;

	target_w = (Uint32)(gpu.window_width > 0 ? gpu.window_width : width);
	target_h = (Uint32)(gpu.window_height > 0 ? gpu.window_height : height);
	if (x < 0 || y < 0 || (Uint32)(x + width) > target_w || (Uint32)(y + height) > target_h)
	{
		target_w = (Uint32)width;
		target_h = (Uint32)height;
		x = 0;
		y = 0;
	}
	if (gpu.window_width > 0 && gpu.window_height > 0)
	{
		scale_x = (float)target_w / (float)gpu.window_width;
		scale_y = (float)target_h / (float)gpu.window_height;
	}

	memset(&tinfo, 0, sizeof(tinfo));
	tinfo.type = SDL_GPU_TEXTURETYPE_2D;
	tinfo.format = gpu.swapchain_format;
	tinfo.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
	tinfo.width = target_w;
	tinfo.height = target_h;
	tinfo.layer_count_or_depth = 1;
	tinfo.num_levels = 1;
	tinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;
	color_tex = SDL_CreateGPUTexture(gpu.device, &tinfo);

	tinfo.format = gpu.depth_format;
	tinfo.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
	depth_tex = SDL_CreateGPUTexture(gpu.device, &tinfo);

	memset(&tbinfo, 0, sizeof(tbinfo));
	tbinfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
	tbinfo.size = (Uint32)((size_t)width * (size_t)height * 4);
	dl_buf = SDL_CreateGPUTransferBuffer(gpu.device, &tbinfo);

	if (color_tex && depth_tex && dl_buf)
	{
		cmdbuf = SDL_AcquireGPUCommandBuffer(gpu.device);
		if (cmdbuf)
		{
			SDL_GPUCopyPass *cpass;
			SDL_GPUTextureRegion src_reg;
			SDL_GPUTextureTransferInfo dst_info;

			SDLGPU_UploadPendingBuffers(cmdbuf);
			SDLGPU_ReplayCommands(cmdbuf, color_tex, depth_tex, target_w, target_h, scale_x, scale_y);

			cpass = SDL_BeginGPUCopyPass(cmdbuf);
			memset(&src_reg, 0, sizeof(src_reg));
			src_reg.texture = color_tex;
			src_reg.x = (Uint32)x;
			src_reg.y = target_h - (Uint32)(y + height);
			src_reg.w = (Uint32)width;
			src_reg.h = (Uint32)height;
			src_reg.d = 1;

			memset(&dst_info, 0, sizeof(dst_info));
			dst_info.transfer_buffer = dl_buf;
			dst_info.offset = 0;
			dst_info.pixels_per_row = (Uint32)width;
			dst_info.rows_per_layer = (Uint32)height;

			SDL_DownloadFromGPUTexture(cpass, &src_reg, &dst_info);
			SDL_EndGPUCopyPass(cpass);

			fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmdbuf);
			if (fence)
			{
				const unsigned char *mapped;
				SDL_WaitForGPUFences(gpu.device, true, &fence, 1);
				SDL_ReleaseGPUFence(gpu.device, fence);
				mapped = (const unsigned char *)SDL_MapGPUTransferBuffer(gpu.device, dl_buf, false);
				if (mapped)
				{
					qboolean is_rgba = (gpu.swapchain_format == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM || gpu.swapchain_format == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB);
					row_bytes = (size_t)width * 4;
					// Flip vertically to match OpenGL bottom-to-top glReadPixels BGRA convention
					for (row = 0; row < height; row++)
					{
						const unsigned char *srow = mapped + (size_t)(height - 1 - row) * row_bytes;
						unsigned char *drow = outpixels + (size_t)row * row_bytes;
						if (is_rgba)
						{
							int col;
							for (col = 0; col < width * 4; col += 4)
							{
								drow[col + 0] = srow[col + 2];
								drow[col + 1] = srow[col + 1];
								drow[col + 2] = srow[col + 0];
								drow[col + 3] = 255;
							}
						}
						else
						{
							memcpy(drow, srow, row_bytes);
						}
					}
					SDL_UnmapGPUTransferBuffer(gpu.device, dl_buf);
				}
			}
		}
	}

	if (dl_buf)    SDL_ReleaseGPUTransferBuffer(gpu.device, dl_buf);
	if (depth_tex) SDL_ReleaseGPUTexture(gpu.device, depth_tex);
	if (color_tex) SDL_ReleaseGPUTexture(gpu.device, color_tex);
}

static SDL_GPUTextureFormat SDLGPU_MapTextureFormat(textype_t textype)
{
	switch (textype)
	{
	case TEXTYPE_BGRA:
	case TEXTYPE_PALETTE:
	case TEXTYPE_COLORBUFFER:
		return SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
	case TEXTYPE_SRGB_BGRA:
	case TEXTYPE_SRGB_PALETTE:
		return SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM_SRGB;
	case TEXTYPE_RGBA:
		return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
	case TEXTYPE_SRGB_RGBA:
		return SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
	case TEXTYPE_ALPHA:
		return SDL_GPU_TEXTUREFORMAT_A8_UNORM;
	case TEXTYPE_DXT1:
	case TEXTYPE_DXT1A:
		return SDL_GPU_TEXTUREFORMAT_BC1_RGBA_UNORM;
	case TEXTYPE_SRGB_DXT1:
	case TEXTYPE_SRGB_DXT1A:
		return SDL_GPU_TEXTUREFORMAT_BC1_RGBA_UNORM_SRGB;
	case TEXTYPE_DXT3:
		return SDL_GPU_TEXTUREFORMAT_BC2_RGBA_UNORM;
	case TEXTYPE_SRGB_DXT3:
		return SDL_GPU_TEXTUREFORMAT_BC2_RGBA_UNORM_SRGB;
	case TEXTYPE_DXT5:
		return SDL_GPU_TEXTUREFORMAT_BC3_RGBA_UNORM;
	case TEXTYPE_SRGB_DXT5:
		return SDL_GPU_TEXTUREFORMAT_BC3_RGBA_UNORM_SRGB;
	case TEXTYPE_COLORBUFFER16F:
		return SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
	case TEXTYPE_COLORBUFFER32F:
		return SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT;
	default:
		return SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
	}
}

int SDLGPU_CreateTexture2D(int width, int height, int miplevels, textype_t textype, int flags)
{
	int slot;
	SDL_GPUTextureCreateInfo tinfo;
	SDL_GPUTexture *tex;
	SDL_GPUTextureFormat fmt;
	int sampler_idx;

	if (!gpu.initialized || width <= 0 || height <= 0)
		return 0;

	if (miplevels < 1)
		miplevels = 1;

	for (slot = 1; slot < MAX_SDLGPU_TEXTURES; slot++)
	{
		if (!gpu.textures[slot].used)
			break;
	}
	if (slot >= MAX_SDLGPU_TEXTURES)
	{
		Con_Printf("SDLGPU_CreateTexture2D: out of texture slots\n");
		return 0;
	}

	fmt = SDLGPU_MapTextureFormat(textype);
	memset(&tinfo, 0, sizeof(tinfo));
	tinfo.type = SDL_GPU_TEXTURETYPE_2D;
	tinfo.format = fmt;
	tinfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
	if (flags & TEXF_RENDERTARGET)
		tinfo.usage |= SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
	tinfo.width = (Uint32)width;
	tinfo.height = (Uint32)height;
	tinfo.layer_count_or_depth = 1;
	tinfo.num_levels = (Uint32)miplevels;
	tinfo.sample_count = SDL_GPU_SAMPLECOUNT_1;

	tex = SDL_CreateGPUTexture(gpu.device, &tinfo);
	if (!tex)
	{
		Con_Printf("SDLGPU_CreateTexture2D(%dx%d, mips=%d, fmt=%d) failed: %s\n", width, height, miplevels, (int)fmt, SDL_GetError());
		return 0;
	}

	sampler_idx = 0;
	if (!(flags & TEXF_FORCENEAREST))
		sampler_idx |= 1; // linear
	if (flags & TEXF_CLAMP)
		sampler_idx |= 2; // clamp
	if (miplevels > 1)
		sampler_idx |= 4; // mipmap

	gpu.textures[slot].used = true;
	gpu.textures[slot].texture = tex;
	gpu.textures[slot].format = fmt;
	gpu.textures[slot].width = width;
	gpu.textures[slot].height = height;
	gpu.textures[slot].miplevels = miplevels;
	gpu.textures[slot].flags = flags;
	gpu.textures[slot].sampler_idx = sampler_idx;
	return slot;
}

void SDLGPU_UploadTexture2DMip(int texnum, int mip, int x, int y, int width, int height, const void *data, size_t datasize, textype_t textype)
{
	sdlgpu_texslot_t *slot;
	Uint32 off;

	(void)textype;

	if (!gpu.initialized || !data || datasize == 0 || width <= 0 || height <= 0)
		return;
	if (texnum <= 0 || texnum >= MAX_SDLGPU_TEXTURES || !gpu.textures[texnum].used || !gpu.textures[texnum].texture)
		return;

	slot = &gpu.textures[texnum];
	if (mip < 0 || mip >= slot->miplevels)
		return;

	if (gpu.upload_transfer && datasize <= SDLGPU_UPLOAD_BUF_SIZE)
	{
		off = (gpu.upload_used + 15u) & ~15u;
		if (off + (Uint32)datasize > SDLGPU_UPLOAD_BUF_SIZE || gpu.num_tex_uploads >= MAX_SDLGPU_TEX_UPLOADS)
		{
			SDLGPU_FlushPendingUploads();
			off = 0;
		}
		if (!gpu.upload_map)
			gpu.upload_map = (unsigned char *)SDL_MapGPUTransferBuffer(gpu.device, gpu.upload_transfer, gpu.upload_used == 0);
		if (gpu.upload_map)
		{
			sdlgpu_tex_upload_t *u = &gpu.tex_uploads[gpu.num_tex_uploads++];
			memcpy(gpu.upload_map + off, data, datasize);
			u->texture = slot->texture;
			u->src_offset = off;
			u->mip = (Uint32)mip;
			u->x = (Uint32)x;
			u->y = (Uint32)y;
			u->w = (Uint32)width;
			u->h = (Uint32)height;
			gpu.upload_used = off + (Uint32)datasize;
			return;
		}
	}

	// Fallback for oversized (>16 MB) single-mip upload
	{
		SDL_GPUTransferBufferCreateInfo tbinfo;
		SDL_GPUTransferBuffer *tb;
		void *mapped;
		SDL_GPUCommandBuffer *cmd;
		SDL_GPUCopyPass *cpass;
		SDL_GPUTextureTransferInfo src;
		SDL_GPUTextureRegion dst;

		memset(&tbinfo, 0, sizeof(tbinfo));
		tbinfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		tbinfo.size = (Uint32)datasize;
		tb = SDL_CreateGPUTransferBuffer(gpu.device, &tbinfo);
		if (!tb)
			return;

		mapped = SDL_MapGPUTransferBuffer(gpu.device, tb, false);
		if (mapped)
		{
			memcpy(mapped, data, datasize);
			SDL_UnmapGPUTransferBuffer(gpu.device, tb);
		}

		cmd = SDL_AcquireGPUCommandBuffer(gpu.device);
		if (cmd)
		{
			cpass = SDL_BeginGPUCopyPass(cmd);
			memset(&src, 0, sizeof(src));
			src.transfer_buffer = tb;
			src.offset = 0;
			memset(&dst, 0, sizeof(dst));
			dst.texture = slot->texture;
			dst.mip_level = (Uint32)mip;
			dst.x = (Uint32)x;
			dst.y = (Uint32)y;
			dst.w = (Uint32)width;
			dst.h = (Uint32)height;
			dst.d = 1;
			SDL_UploadToGPUTexture(cpass, &src, &dst, false);
			SDL_EndGPUCopyPass(cpass);
			SDL_SubmitGPUCommandBuffer(cmd);
		}
		SDL_ReleaseGPUTransferBuffer(gpu.device, tb);
	}
}

void SDLGPU_DestroyTexture(int texnum)
{
	if (!gpu.initialized || texnum <= 0 || texnum >= MAX_SDLGPU_TEXTURES)
		return;
	if (gpu.num_tex_uploads > 0 || gpu.num_buf_uploads > 0)
		SDLGPU_FlushPendingUploads();
	if (gpu.frame_presented)
		SDLGPU_BeginFrame();
	if (gpu.textures[texnum].used)
	{
		if (gpu.textures[texnum].texture)
			SDL_ReleaseGPUTexture(gpu.device, gpu.textures[texnum].texture);
		gpu.textures[texnum].used = false;
		gpu.textures[texnum].texture = NULL;
	}
}

void *SDLGPU_CreateBuffer(const void *data, size_t size, qboolean isindexbuffer)
{
	SDL_GPUBufferCreateInfo binfo;
	SDL_GPUBuffer *buf;

	if (!gpu.initialized || !gpu.device || size == 0)
		return NULL;

	memset(&binfo, 0, sizeof(binfo));
	binfo.usage = isindexbuffer ? SDL_GPU_BUFFERUSAGE_INDEX : SDL_GPU_BUFFERUSAGE_VERTEX;
	binfo.size = (Uint32)size;
	buf = SDL_CreateGPUBuffer(gpu.device, &binfo);
	if (!buf)
		return NULL;

	if (data)
		SDLGPU_UpdateBuffer(buf, data, size, 0);

	return (void *)buf;
}

void SDLGPU_UpdateBuffer(void *buf, const void *data, size_t size, size_t offset)
{
	Uint32 off;

	if (!gpu.initialized || !gpu.device || !buf || !data || size == 0)
		return;

	if (gpu.upload_transfer && size <= SDLGPU_UPLOAD_BUF_SIZE)
	{
		off = (gpu.upload_used + 15u) & ~15u;
		if (off + (Uint32)size > SDLGPU_UPLOAD_BUF_SIZE || gpu.num_buf_uploads >= MAX_SDLGPU_BUF_UPLOADS)
		{
			SDLGPU_FlushPendingUploads();
			off = 0;
		}
		if (!gpu.upload_map)
			gpu.upload_map = (unsigned char *)SDL_MapGPUTransferBuffer(gpu.device, gpu.upload_transfer, gpu.upload_used == 0);
		if (gpu.upload_map)
		{
			sdlgpu_buf_upload_t *u = &gpu.buf_uploads[gpu.num_buf_uploads++];
			memcpy(gpu.upload_map + off, data, size);
			u->buffer = (SDL_GPUBuffer *)buf;
			u->src_offset = off;
			u->dst_offset = (Uint32)offset;
			u->size = (Uint32)size;
			gpu.upload_used = off + (Uint32)size;
			return;
		}
	}

	// Fallback for oversized (>16 MB) single buffer upload
	{
		SDL_GPUTransferBufferCreateInfo tbinfo;
		SDL_GPUTransferBuffer *tb;
		void *mapped;
		SDL_GPUCommandBuffer *cmd;
		SDL_GPUCopyPass *cpass;
		SDL_GPUTransferBufferLocation src;
		SDL_GPUBufferRegion dst;

		memset(&tbinfo, 0, sizeof(tbinfo));
		tbinfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
		tbinfo.size = (Uint32)size;
		tb = SDL_CreateGPUTransferBuffer(gpu.device, &tbinfo);
		if (!tb)
			return;

		mapped = SDL_MapGPUTransferBuffer(gpu.device, tb, false);
		if (mapped)
		{
			memcpy(mapped, data, size);
			SDL_UnmapGPUTransferBuffer(gpu.device, tb);
		}

		cmd = SDL_AcquireGPUCommandBuffer(gpu.device);
		if (cmd)
		{
			cpass = SDL_BeginGPUCopyPass(cmd);
			src.transfer_buffer = tb;
			src.offset = 0;
			dst.buffer = (SDL_GPUBuffer *)buf;
			dst.offset = (Uint32)offset;
			dst.size = (Uint32)size;
			SDL_UploadToGPUBuffer(cpass, &src, &dst, false);
			SDL_EndGPUCopyPass(cpass);
			SDL_SubmitGPUCommandBuffer(cmd);
		}
		SDL_ReleaseGPUTransferBuffer(gpu.device, tb);
	}
}

void SDLGPU_DestroyBuffer(void *buf)
{
	if (!gpu.initialized || !gpu.device || !buf)
		return;
	if (gpu.num_tex_uploads > 0 || gpu.num_buf_uploads > 0)
		SDLGPU_FlushPendingUploads();
	if (gpu.frame_presented)
		SDLGPU_BeginFrame();
	SDL_ReleaseGPUBuffer(gpu.device, (SDL_GPUBuffer *)buf);
}

#endif // DP_SDL3
