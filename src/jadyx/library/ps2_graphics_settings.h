// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <array>
#include <charconv>
#include <span>
#include <string>
#include <string_view>
#include <algorithm>
#include <vector>
#include <map>
#include <iterator>

namespace Jadyx {
// Only native settings confirmed in the pinned XBSX2 source are exposed here.
// -1 means leave the engine value untouched (Resolution uses legacy sentinel 0).
enum class Ps2Page : unsigned { Graphics, Audio, Controls, System, Saves, Count };
enum class Ps2Value : unsigned { Toggle, Resolution, Aspect, Percent, Milliseconds, File, Binding,
    TextureFilter, PresentFilter, Deinterlace, Dither, BlendAccuracy, TexturePreload, CAS, Anisotropy,
    AudioSync, AudioExpansion, EERate, EESkip, Speed, ControllerType, Rounding, CompressionType, CompressionLevel, MacroTrigger, MacroTarget, Frames, Hotkey, MacroBank, UsbDevice, UsbSubtype, CreateCard, CreateHdd, BackupCard, DnsMode, Octet, ShotSize, ShotFormat, Pixels, SpriteLevel, ClutMode, GpuClut, AutoFlush, InsideRt, DepthLimit, RoundSprite, DirtyBilinear, HalfPixel, NativeScale, TvShader, HwDownload, GsCompression, TriFilter, SignedOffset, Alignment, Seconds, Integer, OsdPosition, AudioBackend, AudioBlock, AudioSignedPercent, RtcYear, FmvAspect, WheelDamping, AudioEndpoint, TenthsPercent, UsbEndpoint, UsbBinding };
struct Ps2Row {
    Ps2Page page;
    const char* section;
    const char* key;
    const wchar_t* en;
    const wchar_t* pt;
    Ps2Value type;
    int min, max, step;
    unsigned pad{}; // 0 = shared, otherwise native Pad1..Pad8
    unsigned macro{}; // 0 = standard bindings, 1..16 = a specific macro
};
// Explicit element type avoids a deduction-guide pack with over a thousand rows.
inline constexpr std::array<Ps2Row, 1616> Ps2Rows{
    Ps2Row{Ps2Page::Graphics,"Graphics","SyncToHostRefreshRate",L"Sync to host refresh rate",L"Sincronizar à frequência da tela",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UseVSyncForTiming",L"Use host VSync timing",L"Usar temporização VSync do host",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","SoftwareMipmaps",L"Software renderer mipmapping",L"Mipmapping por software",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UseDebugDevice",L"Graphics debug device",L"Dispositivo gráfico de depuração",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UseDebugBlend",L"Debug blending",L"Blending de depuração",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","FMVAspectRatioSwitch",L"FMV aspect override",L"Proporção de vídeos FMV",Ps2Value::FmvAspect,0,4,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Resolution",L"Internal resolution",L"Resolução interna",Ps2Value::Resolution,1,8,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Vsync",L"VSync",L"VSync",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Aspect",L"Aspect ratio",L"Proporção de tela",Ps2Value::Aspect,0,5,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Widescreen",L"Widescreen patches",L"Patches widescreen",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","NoInterlace",L"No-interlace patches",L"Patches sem entrelaçamento",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","TextureFilter",L"Texture filtering",L"Filtragem de texturas",Ps2Value::TextureFilter,0,3,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","PresentFilter",L"Display filtering",L"Filtragem de tela",Ps2Value::PresentFilter,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Deinterlace",L"Deinterlacing",L"Desentrelaçamento",Ps2Value::Deinterlace,0,9,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Dither",L"Dithering",L"Pontilhamento",Ps2Value::Dither,0,3,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","BlendAccuracy",L"Blending accuracy",L"Precisão de blending",Ps2Value::BlendAccuracy,0,5,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","TexturePreload",L"Texture preloading",L"Pré-carregamento de texturas",Ps2Value::TexturePreload,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","CAS",L"Contrast adaptive sharpening",L"Nitidez adaptativa CAS",Ps2Value::CAS,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","CASSharpness",L"CAS sharpness",L"Intensidade CAS",Ps2Value::Percent,0,100,5},
    Ps2Row{Ps2Page::Graphics,"Graphics","Anisotropy",L"Anisotropic filtering",L"Filtragem anisotrópica",Ps2Value::Anisotropy,0,4,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","IntegerScale",L"Integer scaling",L"Escala inteira",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DisableInterlaceOffset",L"Disable interlace offset",L"Desativar deslocamento entrelaçado",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ScreenOffsets",L"Screen offsets",L"Deslocamentos de tela",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","Overscan",L"Show overscan",L"Mostrar overscan",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","FXAA",L"FXAA",L"FXAA",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","HardwareMipmaps",L"Hardware mipmapping",L"Mipmapping por hardware",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","AA1",L"Edge anti-aliasing (AA1)",L"Antisserrilhamento de bordas (AA1)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","AccurateAlpha",L"Accurate alpha test",L"Teste alfa preciso",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","SkipDuplicate",L"Skip duplicate frames",L"Pular quadros duplicados",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowFPS",L"Show FPS",L"Mostrar FPS",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowSpeed",L"Show emulation speed",L"Mostrar velocidade",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowVPS",L"Show VPS",L"Mostrar VPS",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowResolution",L"Show internal resolution",L"Mostrar resolução interna",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowCPU",L"Show CPU usage",L"Mostrar uso de CPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowGPU",L"Show GPU usage",L"Mostrar uso de GPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShowIndicators",L"Show status indicators",L"Mostrar indicadores de estado",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdBoldText",L"Bold OSD text",L"Texto OSD em negrito",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowVersion",L"Show emulator version",L"Mostrar versão do emulador",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowHardwareInfo",L"Show hardware information",L"Mostrar informações de hardware",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowGSStats",L"Show GS statistics",L"Mostrar estatísticas GS",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowGPUDebug",L"Show GPU debug information",L"Mostrar depuração da GPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowGPUStats",L"Show GPU pipeline statistics",L"Mostrar estatísticas do pipeline GPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowFrameTimes",L"Show frame times",L"Mostrar tempos de quadro",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowSettings",L"Show active settings",L"Mostrar configurações ativas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdshowPatches",L"Show active patches",L"Mostrar patches ativos",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowInputs",L"Show controller inputs",L"Mostrar entradas dos controles",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowVideoCapture",L"Show video capture status",L"Mostrar estado da captura de vídeo",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowInputRec",L"Show input recording status",L"Mostrar estado da gravação de entradas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdShowTextureReplacements",L"Show texture replacement status",L"Mostrar estado das texturas substitutas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OrganizeScreenshotsByGame",L"Organize screenshots by game",L"Organizar capturas por jogo",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OrganizeVideoCaptureByGame",L"Organize recordings by game",L"Organizar gravações por jogo",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","autoflush_sw",L"Software renderer auto flush",L"Flush automático do renderizador software",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DisablePrimitiveID",L"Disable primitive ID alpha test",L"Desativar teste alfa por ID de primitiva",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","VsyncQueueSize",L"Maximum frame latency",L"Latência máxima de quadros",Ps2Value::Frames,0,3,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","extrathreads",L"Software rendering threads",L"Threads de renderização por software",Ps2Value::Integer,0,10,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdMessagesPos",L"OSD message position",L"Posição das mensagens OSD",Ps2Value::OsdPosition,0,9,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdPerformancePos",L"OSD performance position",L"Posição do desempenho OSD",Ps2Value::OsdPosition,0,9,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdScale",L"OSD scale",L"Escala OSD",Ps2Value::Percent,25,500,5},
    Ps2Row{Ps2Page::Graphics,"Graphics","OsdMargin",L"OSD margin",L"Margem OSD",Ps2Value::Pixels,0,100,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","pcrtc_antiblur",L"Anti-blur",L"Redução de borrão",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","HWROV",L"Rasterizer ordered views",L"Rasterização ordenada (ROV)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks",L"Manual hardware fixes",L"Correções manuais de hardware",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_CPU_FB_Conversion",L"CPU framebuffer conversion",L"Conversão framebuffer pela CPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_DisableDepthSupport",L"Disable depth conversion",L"Desativar conversão de profundidade",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_Disable_Safe_Features",L"Disable safe features",L"Desativar recursos seguros",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_DisableRenderFixes",L"Disable render fixes",L"Desativar correções de renderização",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","preload_frame_with_gs_data",L"Preload frame data",L"Pré-carregar dados GS",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_DisablePartialInvalidation",L"Disable partial invalidation",L"Desativar invalidação parcial",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_ReadTCOnClose",L"Read targets on close",L"Ler alvos ao fechar",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_EstimateTextureRegion",L"Estimate texture region",L"Estimar região de textura",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","paltex",L"GPU palette conversion",L"Conversão de paleta pela GPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_DrawBuffering",L"Draw buffering",L"Buffer de desenho",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_align_sprite_X",L"Align sprites",L"Alinhar sprites",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_merge_pp_sprite",L"Merge sprites",L"Combinar sprites",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_ForceEvenSpritePosition",L"Force even sprite position",L"Forçar posição par dos sprites",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_NativePaletteDraw",L"Native palette draws",L"Desenho de paleta nativa",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","LoadTextureReplacements",L"Load replacement textures",L"Carregar texturas substitutas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","LoadTextureReplacementsAsync",L"Async replacement loading",L"Carregar texturas assincronamente",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","PrecacheTextureReplacements",L"Precache replacement textures",L"Pré-carregar texturas substitutas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DumpReplaceableTextures",L"Dump textures",L"Exportar texturas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DumpReplaceableMipmaps",L"Dump mipmaps",L"Exportar mipmaps",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DumpTexturesWithFMVActive",L"Dump FMV textures",L"Exportar texturas FMV",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShadeBoost",L"Shade boost",L"Ajuste de cores",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DisableFramebufferFetch",L"Disable framebuffer fetch",L"Desativar leitura framebuffer",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DisableShaderCache",L"Disable shader cache",L"Desativar cache de shaders",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","DisableVertexShaderExpand",L"Disable vertex expansion",L"Desativar expansão de vértices",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ScreenshotSize",L"Screenshot resolution",L"Resolução de captura",Ps2Value::ShotSize,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ScreenshotFormat",L"Screenshot format",L"Formato de captura",Ps2Value::ShotFormat,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ScreenshotQuality",L"Screenshot quality",L"Qualidade de captura",Ps2Value::Percent,1,100,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","StretchY",L"Vertical stretch",L"Esticamento vertical",Ps2Value::Percent,10,300,5},
    Ps2Row{Ps2Page::Graphics,"Graphics","CropLeft",L"Crop left",L"Recorte esquerdo",Ps2Value::Pixels,0,720,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","CropTop",L"Crop top",L"Recorte superior",Ps2Value::Pixels,0,720,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","CropRight",L"Crop right",L"Recorte direito",Ps2Value::Pixels,0,720,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","CropBottom",L"Crop bottom",L"Recorte inferior",Ps2Value::Pixels,0,720,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_CPUSpriteRenderBW",L"CPU sprite width index",L"Índice de largura sprite CPU",Ps2Value::Integer,0,10,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_CPUSpriteRenderLevel",L"CPU sprite render level",L"Nível de renderização sprite CPU",Ps2Value::SpriteLevel,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_CPUCLUTRender",L"CPU CLUT rendering",L"Renderização CLUT CPU",Ps2Value::ClutMode,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_GPUTargetCLUTMode",L"GPU target CLUT",L"CLUT alvo GPU",Ps2Value::GpuClut,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_AutoFlushLevel",L"Auto flush",L"Flush automático",Ps2Value::AutoFlush,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_TextureInsideRt",L"Texture inside target",L"Textura dentro do alvo",Ps2Value::InsideRt,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_Limit24BitDepth",L"24-bit depth limit",L"Limite de profundidade 24 bits",Ps2Value::DepthLimit,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_round_sprite_offset",L"Round sprite",L"Arredondamento sprite",Ps2Value::RoundSprite,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_BilinearHack",L"Dirty bilinear upscale",L"Bilinear no upscale",Ps2Value::DirtyBilinear,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_SkipDraw_Start",L"Skip draw start",L"Início skip draw",Ps2Value::Integer,0,5000,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_SkipDraw_End",L"Skip draw end",L"Fim skip draw",Ps2Value::Integer,0,5000,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_HalfPixelOffset",L"Half-pixel offset",L"Deslocamento meio pixel",Ps2Value::HalfPixel,0,5,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_native_scaling",L"Native scaling",L"Escala nativa",Ps2Value::NativeScale,0,4,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShadeBoost_Brightness",L"Brightness",L"Brilho",Ps2Value::Integer,1,100,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShadeBoost_Contrast",L"Contrast",L"Contraste",Ps2Value::Integer,1,100,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShadeBoost_Gamma",L"Gamma",L"Gama",Ps2Value::Integer,1,100,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","ShadeBoost_Saturation",L"Saturation",L"Saturação",Ps2Value::Integer,1,100,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","TVShader",L"TV shader",L"Filtro de TV",Ps2Value::TvShader,0,7,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","HWDownloadMode",L"Hardware download mode",L"Modo de leitura GS",Ps2Value::HwDownload,0,4,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","GSDumpCompression",L"GS dump compression",L"Compressão dump GS",Ps2Value::GsCompression,0,2,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","TriFilterIndex",L"Trilinear filtering",L"Filtragem trilinear",Ps2Value::TriFilter,0,3,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_TCOffsetX",L"Texture offset X",L"Deslocamento textura X",Ps2Value::SignedOffset,0,8192,1},
    Ps2Row{Ps2Page::Graphics,"Graphics","UserHacks_TCOffsetY",L"Texture offset Y",L"Deslocamento textura Y",Ps2Value::SignedOffset,0,8192,1},
    Ps2Row{Ps2Page::Audio,"Audio","Volume",L"Normal volume",L"Volume normal",Ps2Value::Percent,0,200,10},
    Ps2Row{Ps2Page::Audio,"Audio","FastVolume",L"Fast-forward volume",L"Volume em avanço rápido",Ps2Value::Percent,0,200,10},
    Ps2Row{Ps2Page::Audio,"Audio","Mute",L"Mute all sound",L"Silenciar áudio",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Audio,"Audio","Buffer",L"Audio buffer",L"Buffer de áudio",Ps2Value::Milliseconds,10,500,10},
    Ps2Row{Ps2Page::Audio,"Audio","MinimalLatency",L"Minimal output latency",L"Latência mínima",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Audio,"Audio","OutputLatency",L"Output latency",L"Latência de saída",Ps2Value::Milliseconds,1,500,1},
    Ps2Row{Ps2Page::Audio,"Audio","Sync",L"Audio synchronization",L"Sincronização de áudio",Ps2Value::AudioSync,0,1,1},
    Ps2Row{Ps2Page::Audio,"Audio","Expansion",L"Audio expansion",L"Expansão de áudio",Ps2Value::AudioExpansion,0,5,1},
    Ps2Row{Ps2Page::Audio,"Audio","Backend",L"Audio backend",L"Backend de áudio",Ps2Value::AudioBackend,0,2,1},
    Ps2Row{Ps2Page::Audio,"Audio","Driver",L"Audio driver",L"Driver de áudio",Ps2Value::AudioEndpoint,0,0,1},
    Ps2Row{Ps2Page::Audio,"Audio","Device",L"Output device",L"Dispositivo de saída",Ps2Value::AudioEndpoint,0,0,1},
    Ps2Row{Ps2Page::Audio,"Audio","StretchSequenceLengthMS",L"Time stretch sequence",L"Sequência time-stretch",Ps2Value::Milliseconds,20,100,1},
    Ps2Row{Ps2Page::Audio,"Audio","StretchSeekWindowMS",L"Time stretch seek window",L"Janela de busca time-stretch",Ps2Value::Milliseconds,10,30,1},
    Ps2Row{Ps2Page::Audio,"Audio","StretchOverlapMS",L"Time stretch overlap",L"Sobreposição time-stretch",Ps2Value::Milliseconds,5,15,1},
    Ps2Row{Ps2Page::Audio,"Audio","StretchUseQuickSeek",L"Time stretch quick seek",L"Busca rápida time-stretch",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Audio,"Audio","StretchUseAAFilter",L"Time stretch anti-alias filter",L"Filtro antialias time-stretch",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandBlockSize",L"Surround processing block",L"Bloco de processamento surround",Ps2Value::AudioBlock,1,5,1},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandCircularWrap",L"Surround circular wrap (degrees)",L"Expansão circular surround (graus)",Ps2Value::Integer,0,360,5},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandShift",L"Surround shift",L"Deslocamento surround",Ps2Value::AudioSignedPercent,0,200,5},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandDepth",L"Surround depth",L"Profundidade surround",Ps2Value::Percent,0,500,5},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandFocus",L"Surround focus",L"Foco surround",Ps2Value::AudioSignedPercent,0,200,5},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandCenterImage",L"Surround center image",L"Imagem central surround",Ps2Value::Percent,0,100,5},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandFrontSeparation",L"Front speaker separation",L"Separação frontal",Ps2Value::Percent,0,1000,10},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandRearSeparation",L"Rear speaker separation",L"Separação traseira",Ps2Value::Percent,0,1000,10},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandLowCutoff",L"Surround low cutoff",L"Corte inferior surround",Ps2Value::Percent,0,100,1},
    Ps2Row{Ps2Page::Audio,"Audio","ExpandHighCutoff",L"Surround high cutoff",L"Corte superior surround",Ps2Value::Percent,0,100,1},
    Ps2Row{Ps2Page::Controls,"Controls","",L"Controller section",L"Seção do controle",Ps2Value::MacroBank,0,16,1},
    Ps2Row{Ps2Page::Controls,"Controls","EnhancedSDL",L"Enhanced SDL controller mode",L"Modo SDL aprimorado",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","SDLPlayerLED",L"DualSense player LED",L"LED de jogador DualSense",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Multitap1",L"Multitap console port 1",L"Multitap porta 1",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Multitap2",L"Multitap console port 2",L"Multitap porta 2",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Deadzone",L"Player 1 stick deadzone",L"Zona morta do controle 1",Ps2Value::Percent,0,50,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","VibrationLarge",L"Player 1 large motor",L"Vibração forte controle 1",Ps2Value::Percent,0,100,10,1},
    Ps2Row{Ps2Page::Controls,"Controls","VibrationSmall",L"Player 1 small motor",L"Vibração leve controle 1",Ps2Value::Percent,0,100,10,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_ControllerType",L"Controller type",L"Tipo de controle",Ps2Value::ControllerType,0,1,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Deadzone",L"stick deadzone",L"Zona morta do controle",Ps2Value::Percent,0,50,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_VibrationLarge",L"large motor",L"Vibração forte controle",Ps2Value::Percent,0,100,10,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_VibrationSmall",L"small motor",L"Vibração leve controle",Ps2Value::Percent,0,100,10,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Cross",L"Cross",L"Cruz",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Circle",L"Circle",L"Círculo",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Square",L"Square",L"Quadrado",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Triangle",L"Triangle",L"Triângulo",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_L1",L"L1",L"L1",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_R1",L"R1",L"R1",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_L2",L"L2",L"L2",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_R2",L"R2",L"R2",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_L3",L"L3",L"L3",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_R3",L"R3",L"R3",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Select",L"Select",L"Select",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Start",L"Start",L"Start",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Up",L"D-pad up",L"Direcional cima",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Down",L"D-pad down",L"Direcional baixo",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Left",L"D-pad left",L"Direcional esquerda",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_Right",L"D-pad right",L"Direcional direita",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_LUp",L"Left stick up",L"Analógico E cima",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_LDown",L"Left stick down",L"Analógico E baixo",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_LLeft",L"Left stick left",L"Analógico E esquerda",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_LRight",L"Left stick right",L"Analógico E direita",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_RUp",L"Right stick up",L"Analógico D cima",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_RDown",L"Right stick down",L"Analógico D baixo",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_RLeft",L"Right stick left",L"Analógico D esquerda",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Bind_RRight",L"Right stick right",L"Analógico D direita",Ps2Value::Binding,0,24,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,1},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,2},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,3},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,4},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,5},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,6},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,7},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,8},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,9},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,10},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,11},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,12},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,13},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,14},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,15},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,1,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,1},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,2},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,3},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,4},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,5},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,6},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,7},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,8},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,9},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,10},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,11},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,12},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,13},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,14},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,15},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P2_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,2,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,1},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,2},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,3},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,4},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,5},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,6},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,7},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,8},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,9},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,10},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,11},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,12},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,13},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,14},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,15},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P3_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,3,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,1},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,2},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,3},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,4},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,5},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,6},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,7},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,8},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,9},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,10},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,11},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,12},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,13},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,14},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,15},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P4_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,4,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,1},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,2},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,3},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,4},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,5},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,6},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,7},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,8},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,9},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,10},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,11},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,12},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,13},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,14},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,15},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P5_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,5,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,1},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,2},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,3},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,4},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,5},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,6},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,7},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,8},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,9},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,10},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,11},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,12},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,13},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,14},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,15},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P6_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,6,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,1},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,2},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,3},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,4},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,5},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,6},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,7},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,8},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,9},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,10},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,11},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,12},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,13},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,14},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,15},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P7_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,7,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Trigger",L"Macro 1 · Trigger",L"Macro 1 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Target",L"Macro 1 · Target button",L"Macro 1 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Target2",L"Macro 1 · Second target",L"Macro 1 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Frequency",L"Macro 1 · Turbo interval",L"Macro 1 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Pressure",L"Macro 1 · Pressure",L"Macro 1 · Pressão",Ps2Value::Percent,0,100,5,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Deadzone",L"Macro 1 · Trigger deadzone",L"Macro 1 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro1Toggle",L"Macro 1 · Press to toggle",L"Macro 1 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,1},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Trigger",L"Macro 2 · Trigger",L"Macro 2 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Target",L"Macro 2 · Target button",L"Macro 2 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Target2",L"Macro 2 · Second target",L"Macro 2 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Frequency",L"Macro 2 · Turbo interval",L"Macro 2 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Pressure",L"Macro 2 · Pressure",L"Macro 2 · Pressão",Ps2Value::Percent,0,100,5,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Deadzone",L"Macro 2 · Trigger deadzone",L"Macro 2 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro2Toggle",L"Macro 2 · Press to toggle",L"Macro 2 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,2},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Trigger",L"Macro 3 · Trigger",L"Macro 3 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Target",L"Macro 3 · Target button",L"Macro 3 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Target2",L"Macro 3 · Second target",L"Macro 3 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Frequency",L"Macro 3 · Turbo interval",L"Macro 3 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Pressure",L"Macro 3 · Pressure",L"Macro 3 · Pressão",Ps2Value::Percent,0,100,5,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Deadzone",L"Macro 3 · Trigger deadzone",L"Macro 3 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro3Toggle",L"Macro 3 · Press to toggle",L"Macro 3 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,3},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Trigger",L"Macro 4 · Trigger",L"Macro 4 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Target",L"Macro 4 · Target button",L"Macro 4 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Target2",L"Macro 4 · Second target",L"Macro 4 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Frequency",L"Macro 4 · Turbo interval",L"Macro 4 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Pressure",L"Macro 4 · Pressure",L"Macro 4 · Pressão",Ps2Value::Percent,0,100,5,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Deadzone",L"Macro 4 · Trigger deadzone",L"Macro 4 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro4Toggle",L"Macro 4 · Press to toggle",L"Macro 4 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,4},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Trigger",L"Macro 5 · Trigger",L"Macro 5 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Target",L"Macro 5 · Target button",L"Macro 5 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Target2",L"Macro 5 · Second target",L"Macro 5 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Frequency",L"Macro 5 · Turbo interval",L"Macro 5 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Pressure",L"Macro 5 · Pressure",L"Macro 5 · Pressão",Ps2Value::Percent,0,100,5,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Deadzone",L"Macro 5 · Trigger deadzone",L"Macro 5 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro5Toggle",L"Macro 5 · Press to toggle",L"Macro 5 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,5},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Trigger",L"Macro 6 · Trigger",L"Macro 6 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Target",L"Macro 6 · Target button",L"Macro 6 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Target2",L"Macro 6 · Second target",L"Macro 6 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Frequency",L"Macro 6 · Turbo interval",L"Macro 6 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Pressure",L"Macro 6 · Pressure",L"Macro 6 · Pressão",Ps2Value::Percent,0,100,5,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Deadzone",L"Macro 6 · Trigger deadzone",L"Macro 6 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro6Toggle",L"Macro 6 · Press to toggle",L"Macro 6 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,6},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Trigger",L"Macro 7 · Trigger",L"Macro 7 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Target",L"Macro 7 · Target button",L"Macro 7 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Target2",L"Macro 7 · Second target",L"Macro 7 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Frequency",L"Macro 7 · Turbo interval",L"Macro 7 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Pressure",L"Macro 7 · Pressure",L"Macro 7 · Pressão",Ps2Value::Percent,0,100,5,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Deadzone",L"Macro 7 · Trigger deadzone",L"Macro 7 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro7Toggle",L"Macro 7 · Press to toggle",L"Macro 7 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,7},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Trigger",L"Macro 8 · Trigger",L"Macro 8 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Target",L"Macro 8 · Target button",L"Macro 8 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Target2",L"Macro 8 · Second target",L"Macro 8 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Frequency",L"Macro 8 · Turbo interval",L"Macro 8 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Pressure",L"Macro 8 · Pressure",L"Macro 8 · Pressão",Ps2Value::Percent,0,100,5,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Deadzone",L"Macro 8 · Trigger deadzone",L"Macro 8 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro8Toggle",L"Macro 8 · Press to toggle",L"Macro 8 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,8},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Trigger",L"Macro 9 · Trigger",L"Macro 9 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Target",L"Macro 9 · Target button",L"Macro 9 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Target2",L"Macro 9 · Second target",L"Macro 9 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Frequency",L"Macro 9 · Turbo interval",L"Macro 9 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Pressure",L"Macro 9 · Pressure",L"Macro 9 · Pressão",Ps2Value::Percent,0,100,5,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Deadzone",L"Macro 9 · Trigger deadzone",L"Macro 9 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro9Toggle",L"Macro 9 · Press to toggle",L"Macro 9 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,9},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Trigger",L"Macro 10 · Trigger",L"Macro 10 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Target",L"Macro 10 · Target button",L"Macro 10 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Target2",L"Macro 10 · Second target",L"Macro 10 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Frequency",L"Macro 10 · Turbo interval",L"Macro 10 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Pressure",L"Macro 10 · Pressure",L"Macro 10 · Pressão",Ps2Value::Percent,0,100,5,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Deadzone",L"Macro 10 · Trigger deadzone",L"Macro 10 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro10Toggle",L"Macro 10 · Press to toggle",L"Macro 10 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,10},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Trigger",L"Macro 11 · Trigger",L"Macro 11 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Target",L"Macro 11 · Target button",L"Macro 11 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Target2",L"Macro 11 · Second target",L"Macro 11 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Frequency",L"Macro 11 · Turbo interval",L"Macro 11 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Pressure",L"Macro 11 · Pressure",L"Macro 11 · Pressão",Ps2Value::Percent,0,100,5,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Deadzone",L"Macro 11 · Trigger deadzone",L"Macro 11 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro11Toggle",L"Macro 11 · Press to toggle",L"Macro 11 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,11},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Trigger",L"Macro 12 · Trigger",L"Macro 12 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Target",L"Macro 12 · Target button",L"Macro 12 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Target2",L"Macro 12 · Second target",L"Macro 12 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Frequency",L"Macro 12 · Turbo interval",L"Macro 12 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Pressure",L"Macro 12 · Pressure",L"Macro 12 · Pressão",Ps2Value::Percent,0,100,5,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Deadzone",L"Macro 12 · Trigger deadzone",L"Macro 12 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro12Toggle",L"Macro 12 · Press to toggle",L"Macro 12 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,12},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Trigger",L"Macro 13 · Trigger",L"Macro 13 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Target",L"Macro 13 · Target button",L"Macro 13 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Target2",L"Macro 13 · Second target",L"Macro 13 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Frequency",L"Macro 13 · Turbo interval",L"Macro 13 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Pressure",L"Macro 13 · Pressure",L"Macro 13 · Pressão",Ps2Value::Percent,0,100,5,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Deadzone",L"Macro 13 · Trigger deadzone",L"Macro 13 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro13Toggle",L"Macro 13 · Press to toggle",L"Macro 13 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,13},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Trigger",L"Macro 14 · Trigger",L"Macro 14 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Target",L"Macro 14 · Target button",L"Macro 14 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Target2",L"Macro 14 · Second target",L"Macro 14 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Frequency",L"Macro 14 · Turbo interval",L"Macro 14 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Pressure",L"Macro 14 · Pressure",L"Macro 14 · Pressão",Ps2Value::Percent,0,100,5,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Deadzone",L"Macro 14 · Trigger deadzone",L"Macro 14 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro14Toggle",L"Macro 14 · Press to toggle",L"Macro 14 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,14},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Trigger",L"Macro 15 · Trigger",L"Macro 15 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Target",L"Macro 15 · Target button",L"Macro 15 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Target2",L"Macro 15 · Second target",L"Macro 15 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Frequency",L"Macro 15 · Turbo interval",L"Macro 15 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Pressure",L"Macro 15 · Pressure",L"Macro 15 · Pressão",Ps2Value::Percent,0,100,5,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Deadzone",L"Macro 15 · Trigger deadzone",L"Macro 15 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro15Toggle",L"Macro 15 · Press to toggle",L"Macro 15 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,15},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Trigger",L"Macro 16 · Trigger",L"Macro 16 · Gatilho",Ps2Value::MacroTrigger,0,24,1,8,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Target",L"Macro 16 · Target button",L"Macro 16 · Botão alvo",Ps2Value::MacroTarget,0,24,1,8,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Target2",L"Macro 16 · Second target",L"Macro 16 · Segundo botão",Ps2Value::MacroTarget,0,24,1,8,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Frequency",L"Macro 16 · Turbo interval",L"Macro 16 · Intervalo turbo",Ps2Value::Frames,0,120,1,8,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Pressure",L"Macro 16 · Pressure",L"Macro 16 · Pressão",Ps2Value::Percent,0,100,5,8,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Deadzone",L"Macro 16 · Trigger deadzone",L"Macro 16 · Zona morta do gatilho",Ps2Value::Percent,0,100,5,8,16},
    Ps2Row{Ps2Page::Controls,"Controls","P8_Macro16Toggle",L"Macro 16 · Press to toggle",L"Macro 16 · Alternar ao pressionar",Ps2Value::Toggle,0,1,1,8,16},
    Ps2Row{Ps2Page::System,"System","EnableThreadPinning",L"Thread pinning",L"Fixar threads aos núcleos",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","CdvdPrecache",L"Precache disc in RAM",L"Pré-carregar disco na RAM",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","CdvdVerboseReads",L"Verbose disc reads",L"Registro detalhado de leitura de disco",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","HostFs",L"Host filesystem",L"Sistema de arquivos host",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","InhibitScreensaver",L"Inhibit screensaver",L"Impedir proteção de tela",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","WarnAboutUnsafeSettings",L"Warn about unsafe settings",L"Avisar sobre ajustes inseguros",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","ManuallySetRealTimeClock",L"Use manual RTC (on boot)",L"Usar relógio manual (ao iniciar)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","RtcYear",L"RTC year",L"Ano do relógio virtual",Ps2Value::RtcYear,0,99,1},
    Ps2Row{Ps2Page::System,"System","RtcMonth",L"RTC month",L"Mês do relógio virtual",Ps2Value::Integer,1,12,1},
    Ps2Row{Ps2Page::System,"System","RtcDay",L"RTC day",L"Dia do relógio virtual",Ps2Value::Integer,1,31,1},
    Ps2Row{Ps2Page::System,"System","RtcHour",L"RTC hour",L"Hora do relógio virtual",Ps2Value::Integer,0,23,1},
    Ps2Row{Ps2Page::System,"System","RtcMinute",L"RTC minute",L"Minuto do relógio virtual",Ps2Value::Integer,0,59,1},
    Ps2Row{Ps2Page::System,"System","RtcSecond",L"RTC second",L"Segundo do relógio virtual",Ps2Value::Integer,0,59,1},
    Ps2Row{Ps2Page::System,"System","EnableEE",L"EE recompiler",L"Recompilador EE",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EnableIOP",L"IOP recompiler",L"Recompilador IOP",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EnableVU0",L"VU0 recompiler",L"Recompilador VU0",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EnableVU1",L"VU1 recompiler",L"Recompilador VU1",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EnableFastmem",L"Fast memory access",L"Acesso rápido à memória",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","PauseOnTLBMiss",L"Pause on TLB miss",L"Pausar em falha de TLB",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","ExtraMemory",L"Extended RAM (dev console)",L"RAM estendida (console dev)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","BiosFile",L"BIOS file (internal)",L"Arquivo BIOS (interno)",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::System,"System","FastBoot",L"Fast boot",L"Inicialização rápida",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","FastForwardBoot",L"Fast-forward boot",L"Acelerar inicialização",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","GameFixes",L"Automatic game fixes",L"Correções automáticas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","Cheats",L"Enable cheats",L"Ativar cheats",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","Patches",L"Enable patches",L"Ativar patches",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EECycleRate",L"EE cycle rate",L"Clock do Emotion Engine",Ps2Value::EERate,0,6,1},
    Ps2Row{Ps2Page::System,"System","EECycleSkip",L"EE cycle skipping",L"Salto de ciclos EE",Ps2Value::EESkip,0,3,1},
    Ps2Row{Ps2Page::System,"System","MTVU",L"Multithreaded VU1",L"VU1 multithread (MTVU)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","FastCDVD",L"Fast disc access",L"Acesso rápido ao disco",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","NormalSpeed",L"Normal emulation speed",L"Velocidade normal",Ps2Value::Speed,0,15,1},
    Ps2Row{Ps2Page::System,"System","FastSpeed",L"Fast-forward speed",L"Velocidade do avanço rápido",Ps2Value::Speed,0,15,1},
    Ps2Row{Ps2Page::System,"System","SlowSpeed",L"Slow-motion speed",L"Velocidade da câmera lenta",Ps2Value::Speed,0,15,1},
    Ps2Row{Ps2Page::System,"System","FpuMulHack",L"FPU multiply fix",L"Correção multiplicação FPU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","SoftwareRendererFMVHack",L"Software FMV renderer",L"Renderização FMV por software",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","SkipMPEGHack",L"Skip MPEG videos",L"Pular vídeos MPEG",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","GoemonTlbHack",L"Preload TLB",L"Pré-carregar TLB",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EETimingHack",L"EE timing fix",L"Correção temporização EE",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","InstantDMAHack",L"Instant DMA",L"DMA instantâneo",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","OPHFlagHack",L"OPH flag fix",L"Correção flag OPH",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","GIFFIFOHack",L"Emulate GIF FIFO",L"Emular GIF FIFO",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","DMABusyHack",L"DMA busy fix",L"Correção DMA ocupado",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","VIF1StallHack",L"Delay VIF1 stalls",L"Atrasar stalls VIF1",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","VIFFIFOHack",L"Emulate VIF FIFO",L"Emular VIF FIFO",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","FullVU0SyncHack",L"Full VU0 synchronization",L"Sincronização completa VU0",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","IbitHack",L"VU I-bit fix",L"Correção I-bit VU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","VuAddSubHack",L"VU add/sub fix",L"Correção soma/subtração VU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","VUSyncHack",L"VU sync",L"Sincronização VU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","XgKickHack",L"VU XGKick sync",L"Sincronização XGKick",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","BlitInternalFPSHack",L"Force blit FPS detection",L"Forçar detecção FPS por blit",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","INTC",L"INTC spin detection",L"Detecção spin INTC",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","WaitLoop",L"Wait loop detection",L"Detectar loops de espera",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","VUFlag",L"mVU flag hack",L"Correção flag mVU",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","InstantVU1",L"Instant VU1",L"VU1 instantâneo",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EECache",L"EE cache (slow)",L"Cache EE (lento)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"System","EERounding",L"EE rounding",L"Arredondamento EE",Ps2Value::Rounding,0,3,1},
    Ps2Row{Ps2Page::System,"System","EEDivRounding",L"EE division rounding",L"Arredondamento divisão EE",Ps2Value::Rounding,0,3,1},
    Ps2Row{Ps2Page::System,"System","VU0Rounding",L"VU0 rounding",L"Arredondamento VU0",Ps2Value::Rounding,0,3,1},
    Ps2Row{Ps2Page::System,"System","VU1Rounding",L"VU1 rounding",L"Arredondamento VU1",Ps2Value::Rounding,0,3,1},
    Ps2Row{Ps2Page::System,"Network","Enabled",L"Network adapter (Sockets / Auto)",L"Adaptador de rede (Sockets / Auto)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Network","LogDHCP",L"Log DHCP",L"Registrar DHCP",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Network","LogDNS",L"Log DNS",L"Registrar DNS",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Network","ModeDNS1",L"DNS 1 · mode",L"DNS 1 · modo",Ps2Value::DnsMode,0,2,1},
    Ps2Row{Ps2Page::System,"Network","DNS1Octet1",L"DNS 1 · octet 1",L"DNS 1 · octeto 1",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","DNS1Octet2",L"DNS 1 · octet 2",L"DNS 1 · octeto 2",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","DNS1Octet3",L"DNS 1 · octet 3",L"DNS 1 · octeto 3",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","DNS1Octet4",L"DNS 1 · octet 4",L"DNS 1 · octeto 4",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","ModeDNS2",L"DNS 2 · mode",L"DNS 2 · modo",Ps2Value::DnsMode,0,2,1},
    Ps2Row{Ps2Page::System,"Network","DNS2Octet1",L"DNS 2 · octet 1",L"DNS 2 · octeto 1",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","DNS2Octet2",L"DNS 2 · octet 2",L"DNS 2 · octeto 2",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","DNS2Octet3",L"DNS 2 · octet 3",L"DNS 2 · octeto 3",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","DNS2Octet4",L"DNS 2 · octet 4",L"DNS 2 · octeto 4",Ps2Value::Octet,0,255,1},
    Ps2Row{Ps2Page::System,"Network","HddEnabled",L"Internal HDD",L"HDD interno",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Network","HddFile",L"Internal HDD image (.raw)",L"Imagem HDD interno (.raw)",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::System,"Network","",L"Create HDD image (A)",L"Criar imagem HDD (A)",Ps2Value::CreateHdd,0,5,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1Type",L"USB 1 · device",L"USB 1 · dispositivo",Ps2Value::UsbDevice,0,18,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1Subtype",L"USB 1 · subtype",L"USB 1 · subtipo",Ps2Value::UsbSubtype,0,15,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1input_device_name",L"USB 1 · Capture audio device",L"USB 1 · Dispositivo de captura de áudio",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1output_device_name",L"USB 1 · Headset output device",L"USB 1 · Saída de áudio do headset",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1player1_device_name",L"USB 1 · Player 1 microphone",L"USB 1 · Microfone do jogador 1",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1player2_device_name",L"USB 1 · Player 2 microphone",L"USB 1 · Microfone do jogador 2",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1device_name",L"USB 1 · Video capture device",L"USB 1 · Dispositivo de captura de vídeo",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1Image",L"USB 1 · disk image",L"USB 1 · imagem de disco",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2Type",L"USB 2 · device",L"USB 2 · dispositivo",Ps2Value::UsbDevice,0,18,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2Subtype",L"USB 2 · subtype",L"USB 2 · subtipo",Ps2Value::UsbSubtype,0,15,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2input_device_name",L"USB 2 · Capture audio device",L"USB 2 · Dispositivo de captura de áudio",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2output_device_name",L"USB 2 · Headset output device",L"USB 2 · Saída de áudio do headset",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2player1_device_name",L"USB 2 · Player 1 microphone",L"USB 2 · Microfone do jogador 1",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2player2_device_name",L"USB 2 · Player 2 microphone",L"USB 2 · Microfone do jogador 2",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2device_name",L"USB 2 · Video capture device",L"USB 2 · Dispositivo de captura de vídeo",Ps2Value::UsbEndpoint,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2Image",L"USB 2 · disk image",L"USB 2 · imagem de disco",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1SteeringSmoothing",L"USB 1 · Steering smoothing",L"USB 1 · Suavização do volante",Ps2Value::Percent,0,100,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1SteeringDeadzone",L"USB 1 · Steering deadzone",L"USB 1 · Zona morta do volante",Ps2Value::Percent,0,100,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1SteeringCurveExponent",L"USB 1 · Steering damping",L"USB 1 · Amortecimento do volante",Ps2Value::WheelDamping,0,3,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1FfbDropoutWorkaround",L"USB 1 · Force feedback dropout workaround",L"USB 1 · Correção de falhas do force feedback",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1input_latency",L"USB 1 · Input latency",L"USB 1 · Latência de entrada",Ps2Value::Milliseconds,1,1000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1output_latency",L"USB 1 · Output latency",L"USB 1 · Latência de saída",Ps2Value::Milliseconds,1,1000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1custom_config",L"USB 1 · Manual screen setup",L"USB 1 · Configuração manual da tela",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1cursor_scale",L"USB 1 · Crosshair size",L"USB 1 · Tamanho da mira",Ps2Value::Percent,1,1000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1scale_x",L"USB 1 · X sensitivity",L"USB 1 · Sensibilidade X",Ps2Value::TenthsPercent,0,2000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1scale_y",L"USB 1 · Y sensitivity",L"USB 1 · Sensibilidade Y",Ps2Value::TenthsPercent,0,2000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1center_x",L"USB 1 · Screen center X",L"USB 1 · Centro X da tela",Ps2Value::Pixels,0,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1center_y",L"USB 1 · Screen center Y",L"USB 1 · Centro Y da tela",Ps2Value::Pixels,0,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1screen_width",L"USB 1 · Screen width",L"USB 1 · Largura da tela",Ps2Value::Pixels,1,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1screen_height",L"USB 1 · Screen height",L"USB 1 · Altura da tela",Ps2Value::Pixels,1,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1invert_x_axis",L"USB 1 · Invert X axis",L"USB 1 · Inverter eixo X",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1invert_y_axis",L"USB 1 · Invert Y axis",L"USB 1 · Inverter eixo Y",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1invert_z_axis",L"USB 1 · Invert Z axis",L"USB 1 · Inverter eixo Z",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1limit_z_axis",L"USB 1 · Z axis limit",L"USB 1 · Limite do eixo Z",Ps2Value::Integer,100,4095,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1Passthrough",L"USB 1 · Axes passthrough",L"USB 1 · Eixos sem processamento",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1power_notches",L"USB 1 · Power notches",L"USB 1 · Níveis de aceleração",Ps2Value::Integer,3,6,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1brake_notches",L"USB 1 · Brake notches",L"USB 1 · Níveis de frenagem",Ps2Value::Integer,5,8,1},
    Ps2Row{Ps2Page::System,"USB","USBPort1TurntableMultiplier",L"USB 1 · Turntable multiplier",L"USB 1 · Multiplicador do toca-discos",Ps2Value::Integer,0,512,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2SteeringSmoothing",L"USB 2 · Steering smoothing",L"USB 2 · Suavização do volante",Ps2Value::Percent,0,100,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2SteeringDeadzone",L"USB 2 · Steering deadzone",L"USB 2 · Zona morta do volante",Ps2Value::Percent,0,100,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2SteeringCurveExponent",L"USB 2 · Steering damping",L"USB 2 · Amortecimento do volante",Ps2Value::WheelDamping,0,3,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2FfbDropoutWorkaround",L"USB 2 · Force feedback dropout workaround",L"USB 2 · Correção de falhas do force feedback",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2input_latency",L"USB 2 · Input latency",L"USB 2 · Latência de entrada",Ps2Value::Milliseconds,1,1000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2output_latency",L"USB 2 · Output latency",L"USB 2 · Latência de saída",Ps2Value::Milliseconds,1,1000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2custom_config",L"USB 2 · Manual screen setup",L"USB 2 · Configuração manual da tela",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2cursor_scale",L"USB 2 · Crosshair size",L"USB 2 · Tamanho da mira",Ps2Value::Percent,1,1000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2scale_x",L"USB 2 · X sensitivity",L"USB 2 · Sensibilidade X",Ps2Value::TenthsPercent,0,2000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2scale_y",L"USB 2 · Y sensitivity",L"USB 2 · Sensibilidade Y",Ps2Value::TenthsPercent,0,2000,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2center_x",L"USB 2 · Screen center X",L"USB 2 · Centro X da tela",Ps2Value::Pixels,0,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2center_y",L"USB 2 · Screen center Y",L"USB 2 · Centro Y da tela",Ps2Value::Pixels,0,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2screen_width",L"USB 2 · Screen width",L"USB 2 · Largura da tela",Ps2Value::Pixels,1,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2screen_height",L"USB 2 · Screen height",L"USB 2 · Altura da tela",Ps2Value::Pixels,1,1024,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2invert_x_axis",L"USB 2 · Invert X axis",L"USB 2 · Inverter eixo X",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2invert_y_axis",L"USB 2 · Invert Y axis",L"USB 2 · Inverter eixo Y",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2invert_z_axis",L"USB 2 · Invert Z axis",L"USB 2 · Inverter eixo Z",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2limit_z_axis",L"USB 2 · Z axis limit",L"USB 2 · Limite do eixo Z",Ps2Value::Integer,100,4095,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2Passthrough",L"USB 2 · Axes passthrough",L"USB 2 · Eixos sem processamento",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2power_notches",L"USB 2 · Power notches",L"USB 2 · Níveis de aceleração",Ps2Value::Integer,3,6,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2brake_notches",L"USB 2 · Brake notches",L"USB 2 · Níveis de frenagem",Ps2Value::Integer,5,8,1},
    Ps2Row{Ps2Page::System,"USB","USBPort2TurntableMultiplier",L"USB 2 · Turntable multiplier",L"USB 2 · Multiplicador do toca-discos",Ps2Value::Integer,0,512,1},
    Ps2Row{Ps2Page::System,"Hotkeys","ToggleFrameLimit",L"Hotkey · Frame limiter",L"Atalho · Limite de quadros",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","ToggleTurbo",L"Hotkey · Toggle fast-forward",L"Atalho · Alternar avanço rápido",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","HoldTurbo",L"Hotkey · Hold fast-forward",L"Atalho · Manter avanço rápido",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","ToggleSlowMotion",L"Hotkey · Toggle slow motion",L"Atalho · Alternar câmera lenta",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","IncreaseSpeed",L"Hotkey · Increase speed",L"Atalho · Aumentar velocidade",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","DecreaseSpeed",L"Hotkey · Decrease speed",L"Atalho · Reduzir velocidade",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","PreviousSaveStateSlot",L"Hotkey · Previous state slot",L"Atalho · Slot anterior",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","NextSaveStateSlot",L"Hotkey · Next state slot",L"Atalho · Próximo slot",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot",L"Hotkey · Save state",L"Atalho · Salvar estado",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot",L"Hotkey · Load state",L"Atalho · Carregar estado",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","Mute",L"Hotkey · Mute",L"Atalho · Silenciar",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","IncreaseVolume",L"Hotkey · Increase volume",L"Atalho · Aumentar volume",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","DecreaseVolume",L"Hotkey · Decrease volume",L"Atalho · Reduzir volume",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","ReloadPatches",L"Hotkey · Reload patches",L"Atalho · Recarregar patches",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SwapMemCards",L"Hotkey · Swap memory cards",L"Atalho · Trocar memory cards",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadBackupStateFromSlot",L"Hotkey · Load backup state",L"Atalho · Carregar cópia de estado",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateAndSelectNextSlot",L"Hotkey · Save and select next slot",L"Atalho · Salvar e selecionar próximo slot",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SelectNextSlotAndSaveState",L"Hotkey · Select next slot and save",L"Atalho · Selecionar próximo slot e salvar",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot1",L"Hotkey · Save state to slot 1",L"Atalho · Salvar estado no slot 1",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot1",L"Hotkey · Load state from slot 1",L"Atalho · Carregar estado do slot 1",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot2",L"Hotkey · Save state to slot 2",L"Atalho · Salvar estado no slot 2",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot2",L"Hotkey · Load state from slot 2",L"Atalho · Carregar estado do slot 2",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot3",L"Hotkey · Save state to slot 3",L"Atalho · Salvar estado no slot 3",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot3",L"Hotkey · Load state from slot 3",L"Atalho · Carregar estado do slot 3",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot4",L"Hotkey · Save state to slot 4",L"Atalho · Salvar estado no slot 4",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot4",L"Hotkey · Load state from slot 4",L"Atalho · Carregar estado do slot 4",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot5",L"Hotkey · Save state to slot 5",L"Atalho · Salvar estado no slot 5",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot5",L"Hotkey · Load state from slot 5",L"Atalho · Carregar estado do slot 5",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot6",L"Hotkey · Save state to slot 6",L"Atalho · Salvar estado no slot 6",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot6",L"Hotkey · Load state from slot 6",L"Atalho · Carregar estado do slot 6",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot7",L"Hotkey · Save state to slot 7",L"Atalho · Salvar estado no slot 7",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot7",L"Hotkey · Load state from slot 7",L"Atalho · Carregar estado do slot 7",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot8",L"Hotkey · Save state to slot 8",L"Atalho · Salvar estado no slot 8",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot8",L"Hotkey · Load state from slot 8",L"Atalho · Carregar estado do slot 8",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot9",L"Hotkey · Save state to slot 9",L"Atalho · Salvar estado no slot 9",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot9",L"Hotkey · Load state from slot 9",L"Atalho · Carregar estado do slot 9",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","SaveStateToSlot10",L"Hotkey · Save state to slot 10",L"Atalho · Salvar estado no slot 10",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"Hotkeys","LoadStateFromSlot10",L"Hotkey · Load state from slot 10",L"Atalho · Carregar estado do slot 10",Ps2Value::Hotkey,0,36,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding0",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding1",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding2",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding3",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding4",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding5",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding6",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding7",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding8",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding9",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding10",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding11",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding12",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding13",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding14",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding15",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding16",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding17",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding18",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding19",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding20",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding21",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding22",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding23",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding24",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding25",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding26",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding27",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding28",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding29",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding30",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding31",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding32",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding33",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding34",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding35",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding36",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding37",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding38",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding39",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding40",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding41",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding42",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding43",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding44",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding45",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding46",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding47",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding48",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding49",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding50",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding51",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding52",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding53",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding54",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding55",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding56",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding57",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding58",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding59",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding60",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding61",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding62",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort1Binding63",L"USB 1 binding",L"USB 1 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding0",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding1",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding2",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding3",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding4",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding5",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding6",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding7",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding8",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding9",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding10",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding11",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding12",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding13",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding14",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding15",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding16",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding17",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding18",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding19",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding20",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding21",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding22",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding23",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding24",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding25",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding26",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding27",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding28",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding29",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding30",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding31",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding32",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding33",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding34",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding35",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding36",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding37",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding38",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding39",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding40",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding41",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding42",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding43",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding44",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding45",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding46",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding47",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding48",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding49",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding50",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding51",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding52",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding53",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding54",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding55",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding56",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding57",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding58",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding59",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding60",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding61",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding62",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"USBBindings","USBPort2Binding63",L"USB 2 binding",L"USB 2 controle",Ps2Value::UsbBinding,0,0,1},
    Ps2Row{Ps2Page::System,"Achievements","Enabled",L"Enable achievements",L"Ativar conquistas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","ChallengeMode",L"Hardcore (blocks state loading)",L"Hardcore (bloqueia carregar estados)",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","SpectatorMode",L"Spectator mode",L"Modo espectador",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","EncoreMode",L"Encore mode",L"Modo repetição",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","UnofficialTestMode",L"Unofficial achievements",L"Conquistas não oficiais",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","Notifications",L"Achievement notifications",L"Notificações de conquistas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","LeaderboardNotifications",L"Leaderboard notifications",L"Notificações de ranking",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","SoundEffects",L"Sound effects",L"Efeitos sonoros",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","Overlays",L"Achievement overlays",L"Indicadores de conquistas",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","LBOverlays",L"Leaderboard overlays",L"Indicadores de ranking",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::System,"Achievements","NotificationPosition",L"Notification position",L"Posição de notificações",Ps2Value::Alignment,0,8,1},
    Ps2Row{Ps2Page::System,"Achievements","OverlayPosition",L"Overlay position",L"Posição dos indicadores",Ps2Value::Alignment,0,8,1},
    Ps2Row{Ps2Page::System,"Achievements","NotificationsDuration",L"Notification duration",L"Duração das notificações",Ps2Value::Seconds,3,30,1},
    Ps2Row{Ps2Page::System,"Achievements","LeaderboardsDuration",L"Leaderboard notification duration",L"Duração de avisos de ranking",Ps2Value::Seconds,3,30,1},
    Ps2Row{Ps2Page::Saves,"Saves","",L"Create memory card (A)",L"Criar memory card (A)",Ps2Value::CreateCard,0,5,1},
    Ps2Row{Ps2Page::Saves,"Saves","",L"Backup memory card (A)",L"Copiar memory card (A)",Ps2Value::BackupCard,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card1File",L"Slot 1 file (internal)",L"Arquivo do slot 1 (interno)",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card2File",L"Slot 2 file (internal)",L"Arquivo do slot 2 (interno)",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot1",L"Memory card slot 1",L"Memory card 1",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot2",L"Memory card slot 2",L"Memory card 2",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card3File",L"Card 1B file",L"Arquivo memory card 1B",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot3",L"Memory card 1B",L"Memory card 1B",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card4File",L"Card 1C file",L"Arquivo memory card 1C",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot4",L"Memory card 1C",L"Memory card 1C",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card5File",L"Card 1D file",L"Arquivo memory card 1D",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot5",L"Memory card 1D",L"Memory card 1D",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card6File",L"Card 2B file",L"Arquivo memory card 2B",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot6",L"Memory card 2B",L"Memory card 2B",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card7File",L"Card 2C file",L"Arquivo memory card 2C",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot7",L"Memory card 2C",L"Memory card 2C",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","Card8File",L"Card 2D file",L"Arquivo memory card 2D",Ps2Value::File,0,0,1},
    Ps2Row{Ps2Page::Saves,"Saves","Slot8",L"Memory card 2D",L"Memory card 2D",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","BackupSavestate",L"Create save state backups",L"Criar cópias de save states",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot1",L"Start without card 1",L"Iniciar sem cartão 1",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot2",L"Start without card 2",L"Iniciar sem cartão 2",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot3",L"Start without card 3",L"Iniciar sem cartão 3",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot4",L"Start without card 4",L"Iniciar sem cartão 4",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot5",L"Start without card 5",L"Iniciar sem cartão 5",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot6",L"Start without card 6",L"Iniciar sem cartão 6",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot7",L"Start without card 7",L"Iniciar sem cartão 7",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","EjectSlot8",L"Start without card 8",L"Iniciar sem cartão 8",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","SwapPrimaryCards",L"Swap cards 1 and 2 on boot",L"Inverter cartões 1 e 2 ao iniciar",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","SaveOnShutdown",L"Save state on shutdown",L"Salvar estado ao sair",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","ResumeOnBoot",L"Resume last session",L"Retomar última sessão",Ps2Value::Toggle,0,1,1},
    Ps2Row{Ps2Page::Saves,"Saves","CompressionType",L"Save state compression",L"Compressão de save state",Ps2Value::CompressionType,0,2,1},
    Ps2Row{Ps2Page::Saves,"Saves","CompressionLevel",L"Compression level",L"Nível de compressão",Ps2Value::CompressionLevel,0,3,1},
    Ps2Row{Ps2Page::Saves,"Saves","FolderCardFilter",L"Folder card filtering",L"Filtro de memory card em pasta",Ps2Value::Toggle,0,1,1},
};
struct Ps2UsbBindingInfo {
    std::string identity;
    std::wstring label;
    int kind=0;
};
using Ps2UsbBindings=std::map<std::size_t,Ps2UsbBindingInfo>;
inline constexpr std::array<std::string_view,5> Ps2SystemBanks{"System","Network","USB","Hotkeys","USBBindings"};
// Presentation-only groups. Preserve every Ps2Rows index and persisted key.
inline constexpr unsigned Ps2GraphicsBankCount=6;
// Only decision-relevant caveats. The setting name already explains its purpose.
// What an option improves and what it costs, in one line.
inline std::wstring_view Ps2GraphicsHint(std::string_view key,bool pt,bool es=false) {
    struct Hint { std::string_view key; std::wstring_view en,pt,es; };
    static constexpr Hint hints[]{
        {"Resolution",L"Sharper edges and textures. 3x suits Full HD; higher costs more GPU.",
         L"Bordas e texturas mais nítidas. 3x basta para Full HD; acima disso pesa mais na GPU.",
         L"Bordes y texturas más nítidos. 3x basta para Full HD; más exige más GPU."},
        {"Aspect",L"The shape of the picture. Costs nothing.",
         L"O formato da imagem. Não pesa nada.",
         L"La forma de la imagen. No cuesta nada."},
        {"Vsync",L"Avoids a torn picture. May add a little input delay.",
         L"Evita imagem cortada. Pode atrasar um pouco os comandos.",
         L"Evita la imagen cortada. Puede retrasar un poco los mandos."},
        {"SyncToHostRefreshRate",L"Plays at the screen's own rate, so no frame repeats. Costs nothing.",
         L"O jogo segue o ritmo da TV e nenhum quadro se repete. Não pesa nada.",
         L"El juego sigue el ritmo del televisor y ningún cuadro se repite. No cuesta nada."},
        {"UseVSyncForTiming",L"Smoother motion together with the option above.",
         L"Movimento mais suave, junto com a opção de sincronizar com a tela.",
         L"Movimiento más suave, junto con sincronizar con la pantalla."},
        {"SkipDuplicate",L"Saves GPU in 30 FPS games, but motion may be less even.",
         L"Poupa GPU em jogos de 30 FPS, mas o movimento pode ficar menos regular.",
         L"Ahorra GPU en juegos de 30 FPS, pero el movimiento puede ser menos regular."},
        {"Widescreen",L"Shows more of the scene instead of stretching it. Supported games only.",
         L"Mostra mais cenário em vez de esticar a imagem. Só em jogos compatíveis.",
         L"Muestra más escena en vez de estirar. Solo en juegos compatibles."},
        {"NoInterlace",L"Removes shaking lines. Supported games only.",
         L"Tira as linhas tremidas. Só em jogos compatíveis.",
         L"Quita las líneas temblorosas. Solo en juegos compatibles."},
        {"TextureFilter",L"How close textures are softened. PS2 keeps the original look. Costs nothing.",
         L"Suaviza texturas de perto. PS2 mantém o visual original. Não pesa nada.",
         L"Suaviza las texturas de cerca. PS2 mantiene el aspecto original. No cuesta nada."},
        {"PresentFilter",L"How the final picture fits the screen. Costs nothing.",
         L"Como a imagem final se ajusta à tela. Não pesa nada.",
         L"Cómo se ajusta la imagen final a la pantalla. No cuesta nada."},
        {"Deinterlace",L"How interlaced video becomes full frames. Change it if the picture shakes.",
         L"Como o vídeo entrelaçado vira quadro inteiro. Mude se a imagem tremer.",
         L"Cómo el vídeo entrelazado pasa a cuadros completos. Cámbialo si la imagen tiembla."},
        {"Anisotropy",L"Clearer ground and walls in the distance. Costs little.",
         L"Chão e paredes mais nítidos ao longe. Pesa pouco.",
         L"Suelo y paredes más nítidos a lo lejos. Cuesta poco."},
        {"BlendAccuracy",L"Fixes wrong shadows, lights and transparency. High levels cost a lot.",
         L"Corrige sombras, luzes e transparências erradas. Níveis altos pesam bastante.",
         L"Corrige sombras, luces y transparencias. Los niveles altos exigen mucho."},
        {"TexturePreload",L"Less stutter when new textures appear. Uses more memory.",
         L"Menos travadas quando surgem texturas novas. Usa mais memória.",
         L"Menos tirones al aparecer texturas nuevas. Usa más memoria."},
        {"PrecacheTextureReplacements",L"Less stutter with texture packs. Uses more memory.",
         L"Menos travadas com pacotes de textura. Usa mais memória.",
         L"Menos tirones con paquetes de texturas. Usa más memoria."},
        {"FXAA",L"Softens jagged edges and the picture a little. Costs little.",
         L"Suaviza serrilhados, e um pouco a imagem toda. Pesa pouco.",
         L"Suaviza los bordes dentados y un poco la imagen. Cuesta poco."},
        {"IntegerScale",L"Exact pixels, with borders around the picture. Costs nothing.",
         L"Pixels exatos, com bordas em volta da imagem. Não pesa nada.",
         L"Píxeles exactos, con bordes alrededor. No cuesta nada."},
        {"pcrtc_antiblur",L"Undoes the blur some games apply to the final picture. Costs nothing.",
         L"Desfaz o borrão que alguns jogos aplicam na imagem final. Não pesa nada.",
         L"Deshace el desenfoque que algunos juegos aplican. No cuesta nada."},
        {"CAS",L"Brings back detail with sharpening. Costs little.",
         L"Realça os detalhes com nitidez. Pesa pouco.",
         L"Realza los detalles con nitidez. Cuesta poco."},
        {"CASSharpness",L"How strong the sharpening is. Too much shows halos.",
         L"A força da nitidez. Em excesso, cria contornos claros.",
         L"La fuerza de la nitidez. En exceso crea halos."},
        {"HWDownloadMode",L"Faster modes may break some effects.",
         L"Modos mais rápidos podem quebrar alguns efeitos.",
         L"Los modos más rápidos pueden romper algunos efectos."},
        {"UserHacks",L"Change only to fix a problem in a game.",
         L"Altere somente para corrigir um problema do jogo.",
         L"Cámbialo solo para corregir un problema del juego."},
    };
    for(const auto& hint:hints)if(hint.key==key)return pt?hint.pt:es?hint.es:hint.en;
    return {};
}
inline constexpr unsigned Ps2GraphicsBank(std::string_view key) {
    if (key=="Resolution" ||
        key=="Aspect" ||
        key=="FMVAspectRatioSwitch" ||
        key=="Vsync" ||
        key=="UseVSyncForTiming" ||
        key=="SyncToHostRefreshRate" ||
        key=="Widescreen" ||
        key=="NoInterlace" ||
        key=="IntegerScale" ||
        key=="ScreenOffsets" ||
        key=="Overscan" ||
        key=="StretchY" ||
        key=="CropLeft" ||
        key=="CropTop" ||
        key=="CropRight" ||
        key=="CropBottom") return 0;
    if (key=="TextureFilter" ||
        key=="PresentFilter" ||
        key=="Deinterlace" ||
        key=="Dither" ||
        key=="BlendAccuracy" ||
        key=="CAS" ||
        key=="CASSharpness" ||
        key=="Anisotropy" ||
        key=="FXAA" ||
        key=="AA1" ||
        key=="AccurateAlpha" ||
        key=="pcrtc_antiblur" ||
        key=="ShadeBoost" ||
        key=="ShadeBoost_Brightness" ||
        key=="ShadeBoost_Contrast" ||
        key=="ShadeBoost_Gamma" ||
        key=="ShadeBoost_Saturation" ||
        key=="TVShader" ||
        key=="TriFilterIndex") return 1;
    if (key=="SoftwareMipmaps" ||
        key=="HardwareMipmaps" ||
        key=="TexturePreload" ||
        key=="SkipDuplicate" ||
        key=="VsyncQueueSize" ||
        key=="extrathreads" ||
        key=="HWROV" ||
        key=="HWDownloadMode" ||
        key=="DisableShaderCache" ||
        key=="DisableVertexShaderExpand" ||
        key=="DisableFramebufferFetch") return 2;
    if (key=="ShowFPS" ||
        key=="ShowSpeed" ||
        key=="ShowVPS" ||
        key=="ShowResolution" ||
        key=="ShowCPU" ||
        key=="ShowGPU" ||
        key=="ShowIndicators" ||
        key=="OsdBoldText" ||
        key=="OsdShowVersion" ||
        key=="OsdShowHardwareInfo" ||
        key=="OsdShowGSStats" ||
        key=="OsdShowGPUDebug" ||
        key=="OsdShowGPUStats" ||
        key=="OsdShowFrameTimes" ||
        key=="OsdShowSettings" ||
        key=="OsdshowPatches" ||
        key=="OsdShowInputs" ||
        key=="OsdShowVideoCapture" ||
        key=="OsdShowInputRec" ||
        key=="OsdShowTextureReplacements" ||
        key=="OsdMessagesPos" ||
        key=="OsdPerformancePos" ||
        key=="OsdScale" ||
        key=="OsdMargin") return 3;
    if (key=="OrganizeScreenshotsByGame" ||
        key=="OrganizeVideoCaptureByGame" ||
        key=="LoadTextureReplacements" ||
        key=="LoadTextureReplacementsAsync" ||
        key=="PrecacheTextureReplacements" ||
        key=="DumpReplaceableTextures" ||
        key=="DumpReplaceableMipmaps" ||
        key=="DumpTexturesWithFMVActive" ||
        key=="ScreenshotSize" ||
        key=="ScreenshotFormat" ||
        key=="ScreenshotQuality" ||
        key=="GSDumpCompression") return 4;
    return 5; // Advanced / compatibility: every other native graphics setting.
}
inline bool Ps2RowVisible(const Ps2Row& row, Ps2Page page, unsigned pad, unsigned macro, unsigned system_bank = 0, unsigned graphics_bank = Ps2GraphicsBankCount) {
    return row.page == page && (row.pad == 0 || row.pad == pad) &&
        (page != Ps2Page::Graphics || graphics_bank >= Ps2GraphicsBankCount || Ps2GraphicsBank(row.key)==graphics_bank) &&
        (page != Ps2Page::Controls || row.type == Ps2Value::MacroBank || row.macro == macro) &&
        (page != Ps2Page::System || (system_bank < Ps2SystemBanks.size() && row.section == Ps2SystemBanks[system_bank]));
}
inline bool Ps2RowAvailable(std::size_t index,const Ps2UsbBindings* bindings) {
    return index<Ps2Rows.size() && (Ps2Rows[index].type!=Ps2Value::UsbBinding || (bindings && bindings->contains(index)));
}
inline std::size_t Ps2RowCount(Ps2Page page, unsigned pad = 1, unsigned macro = 0, unsigned system_bank = 0,const Ps2UsbBindings* bindings=nullptr, unsigned graphics_bank=Ps2GraphicsBankCount) {
    std::size_t n=0;
    for(std::size_t k=0;k<Ps2Rows.size();++k)
        if(Ps2RowVisible(Ps2Rows[k],page,pad,macro,system_bank,graphics_bank) && Ps2RowAvailable(k,bindings)) ++n;
    return n;
}
inline std::size_t Ps2RowIndex(Ps2Page page, std::size_t row, unsigned pad = 1, unsigned macro = 0, unsigned system_bank = 0,const Ps2UsbBindings* bindings=nullptr, unsigned graphics_bank=Ps2GraphicsBankCount) {
    for (std::size_t n = 0; n < Ps2Rows.size(); ++n)
        if (Ps2RowVisible(Ps2Rows[n], page, pad, macro, system_bank, graphics_bank) && Ps2RowAvailable(n,bindings) && row-- == 0) return n;
    return Ps2Rows.size();
}
inline bool SafePs2Filename(std::string_view name) {
    return !name.empty() && name.size() <= 200 && name != "." && name.find("..") == std::string_view::npos &&
        name.find_first_of("/\\:<>\"|?*\r\n") == std::string_view::npos &&
        std::none_of(name.begin(),name.end(),[](unsigned char ch){return ch < 32;});
}

struct Ps2GraphicsSettings {
    std::array<int, Ps2Rows.size()> values{};
    std::array<std::string, Ps2Rows.size()> files{};
    Ps2GraphicsSettings() { values.fill(-1); }
};
inline bool SafePs2AudioToken(std::string_view token) {
    return token=="default" || (!token.empty() && token.size()<=4096 && token.size()%2==0 &&
        std::all_of(token.begin(),token.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}));
}
inline bool SafePs2UsbBinding(std::string_view token) {
    return !token.empty() && token.size()<=256 &&
        std::all_of(token.begin(),token.end(),[](unsigned char c){return (c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c==':'||c=='_'||c=='-'||c=='.'||c==' ';});
}
inline Ps2GraphicsSettings ParsePs2Graphics(std::string_view text) {
    Ps2GraphicsSettings result;
    std::string_view section;
    while (!text.empty()) {
        const auto end = text.find('\n');
        auto line = text.substr(0, end);
        text = end == std::string_view::npos ? std::string_view{} : text.substr(end + 1);
        if (line.ends_with('\r')) line.remove_suffix(1);
        if (line.starts_with('[') && line.ends_with(']')) { section = line.substr(1, line.size()-2); continue; }
        const auto eq = line.find('=');
        if (eq == std::string_view::npos) continue;
        const auto key = line.substr(0, eq), val = line.substr(eq + 1);
        for (std::size_t k = 0; k < Ps2Rows.size(); ++k)
            if (section == Ps2Rows[k].section && key == Ps2Rows[k].key && ((Ps2Rows[k].type == Ps2Value::File && SafePs2Filename(val)) || ((Ps2Rows[k].type == Ps2Value::AudioEndpoint || Ps2Rows[k].type == Ps2Value::UsbEndpoint) && SafePs2AudioToken(val)) || (Ps2Rows[k].type == Ps2Value::UsbBinding && SafePs2UsbBinding(val))))
                result.files[k] = val;
        int n = 0;
        const auto parsed = std::from_chars(val.data(), val.data() + val.size(), n);
        if (parsed.ec != std::errc{} || parsed.ptr != val.data() + val.size()) continue;
        for (std::size_t k = 0; k < Ps2Rows.size(); ++k) {
            const auto& row = Ps2Rows[k];
            if (section != row.section || key != row.key || (row.type == Ps2Value::File || row.type == Ps2Value::AudioEndpoint || row.type == Ps2Value::UsbEndpoint || row.type == Ps2Value::UsbBinding || row.type == Ps2Value::MacroBank || row.type == Ps2Value::CreateCard || row.type == Ps2Value::CreateHdd || row.type == Ps2Value::BackupCard)) continue;
            if (n == -1 || (row.type == Ps2Value::Resolution && n == 0)) result.values[k] = -1;
            else if (n >= row.min && n <= row.max) result.values[k] = n;
        }
    }
    return result;
}
inline std::string SerializePs2Graphics(const Ps2GraphicsSettings& s) {
    std::string out;
    std::string_view section;
    for (std::size_t k = 0; k < Ps2Rows.size(); ++k) {
        const auto& row = Ps2Rows[k];
        if (row.type == Ps2Value::MacroBank || row.type == Ps2Value::CreateCard || row.type == Ps2Value::CreateHdd || row.type == Ps2Value::BackupCard) continue;
        if (section != row.section) {
            section = row.section; out += '['; out += section; out += "]\n";
        }
        out += row.key; out += '=';
        if (row.type == Ps2Value::File) {
            if (SafePs2Filename(s.files[k])) out += s.files[k];
        } else if(row.type==Ps2Value::AudioEndpoint || row.type==Ps2Value::UsbEndpoint) {
            if(SafePs2AudioToken(s.files[k])) out+=s.files[k];
        } else if(row.type==Ps2Value::UsbBinding) {
            if(SafePs2UsbBinding(s.files[k])) out+=s.files[k];
        } else out += std::to_string(s.values[k]);
        out += '\n';
    }
    return out;
}
struct Ps2AudioCatalogue {
    std::vector<std::pair<std::string,std::wstring>> drivers, devices;
    bool drivers_available{},devices_available{};
};
inline std::size_t Ps2AudioRow(std::string_view key) {
    for(std::size_t k=0;k<Ps2Rows.size();++k)
        if(Ps2Rows[k].page==Ps2Page::Audio && key==Ps2Rows[k].key) return k;
    return Ps2Rows.size();
}
inline int Ps2EffectiveAudioBackend(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game) {
    const auto k=Ps2AudioRow("Backend");
    if(k>=Ps2Rows.size()) return -1;
    return per_game&&current.values[k]<0?global.values[k]:current.values[k];
}
inline std::string Ps2EffectiveAudioToken(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game,std::size_t k) {
    if(k>=Ps2Rows.size()) return {};
    if(!current.files[k].empty() || !per_game) return current.files[k];
    const auto backend=Ps2AudioRow("Backend");
    if(backend<Ps2Rows.size() && current.values[backend]>=0 && current.values[backend]!=global.values[backend]) return "default";
    const auto driver=Ps2AudioRow("Driver");
    if(k!=driver && driver<Ps2Rows.size() && !current.files[driver].empty() && current.files[driver]!=global.files[driver]) return "default";
    return global.files[k];
}
inline bool CyclePs2AudioEndpoint(Ps2GraphicsSettings& settings,const Ps2AudioCatalogue& catalogue,std::size_t k,bool previous) {
    const bool driver=std::string_view(Ps2Rows[k].key)=="Driver";
    const auto& entries=driver?catalogue.drivers:catalogue.devices;
    if(!(driver?catalogue.drivers_available:catalogue.devices_available)) return false;
    auto& value=settings.files[k];
    const auto found=std::find_if(entries.begin(),entries.end(),[&](const auto& item){return item.first==value;});
    const auto count=entries.size()+1;
    const auto current=found==entries.end()?0:static_cast<std::size_t>(found-entries.begin())+1;
    const auto next=(current+(previous?count-1:1))%count;
    value=next?entries[next-1].first:std::string{};
    return true;
}
inline std::wstring Ps2AudioEndpointLabel(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game,const Ps2AudioCatalogue& catalogue,std::size_t k,bool pt) {
    const bool driver=std::string_view(Ps2Rows[k].key)=="Driver";
    if(!(driver?catalogue.drivers_available:catalogue.devices_available))
        return pt?L"Selecione o backend":L"Select backend";
    const auto value=Ps2EffectiveAudioToken(current,global,per_game,k);
    if(value.empty()) return pt?L"Padrão do dispositivo":L"Device default";
    if(value=="default") return pt?L"Padrão do sistema":L"System default";
    const auto& entries=driver?catalogue.drivers:catalogue.devices;
    const auto found=std::find_if(entries.begin(),entries.end(),[&](const auto& item){return item.first==value;});
    return found==entries.end()?(pt?L"Indisponível":L"Unavailable"):found->second;
}
struct Ps2UsbCatalogue {
    std::array<std::vector<std::wstring>, 19> subtypes;
    std::array<bool, 19> available{};
};
inline std::size_t Ps2UsbRow(std::size_t index, Ps2Value type) {
    if (index >= Ps2Rows.size()) return Ps2Rows.size();
    const std::string_view key = Ps2Rows[index].key;
    if (!key.starts_with("USBPort1") && !key.starts_with("USBPort2")) return Ps2Rows.size();
    for (std::size_t k=0; k<Ps2Rows.size(); ++k)
        if (Ps2Rows[k].type == type && std::string_view(Ps2Rows[k].key).substr(0,8) == key.substr(0,8))
            return k;
    return Ps2Rows.size();
}
inline int Ps2EffectiveUsbType(const Ps2GraphicsSettings& current, const Ps2GraphicsSettings& global,
                               bool per_game, std::size_t index) {
    const auto k=Ps2UsbRow(index,Ps2Value::UsbDevice);
    if(k>=Ps2Rows.size()) return -1;
    return per_game && current.values[k]<0 ? global.values[k] : current.values[k];
}
struct Ps2UsbEndpointList {
    int status=-1;
    std::vector<std::pair<std::string,std::wstring>> entries;
};
using Ps2UsbEndpoints=std::map<std::size_t,Ps2UsbEndpointList>;
inline int Ps2EffectiveUsbSubtype(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game,std::size_t index) {
    const auto sub=Ps2UsbRow(index,Ps2Value::UsbSubtype),type=Ps2UsbRow(index,Ps2Value::UsbDevice);
    if(sub>=Ps2Rows.size() || type>=Ps2Rows.size()) return 0;
    if(current.values[sub]>=0) return current.values[sub];
    if(per_game && (current.values[type]<0 || current.values[type]==global.values[type]) && global.values[sub]>=0) return global.values[sub];
    return 0;
}
inline bool Ps2UsbSamePort(std::size_t a,std::size_t b) {
    if(a>=Ps2Rows.size() || b>=Ps2Rows.size()) return false;
    const std::string_view ka=Ps2Rows[a].key,kb=Ps2Rows[b].key;
    return ka.starts_with("USBPort") && kb.starts_with("USBPort") && ka.substr(0,8)==kb.substr(0,8);
}
inline void ClearPs2UsbEndpoints(Ps2GraphicsSettings& settings,std::size_t index) {
    for(std::size_t k=0;k<Ps2Rows.size();++k)
        if((Ps2Rows[k].type==Ps2Value::UsbEndpoint || Ps2Rows[k].type==Ps2Value::UsbBinding) && Ps2UsbSamePort(k,index)) settings.files[k].clear();
}
inline std::string Ps2EffectiveUsbEndpoint(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game,std::size_t k) {
    if(!current.files[k].empty() || !per_game) return current.files[k];
    if(Ps2EffectiveUsbType(current,global,true,k)!=Ps2EffectiveUsbType(global,global,false,k) ||
       Ps2EffectiveUsbSubtype(current,global,true,k)!=Ps2EffectiveUsbSubtype(global,global,false,k)) return {};
    return global.files[k];
}
inline bool CyclePs2UsbEndpoint(Ps2GraphicsSettings& settings,const Ps2UsbEndpoints& catalogue,std::size_t k,bool previous) {
    const auto it=catalogue.find(k);
    if(it==catalogue.end() || it->second.status<0 || it->second.entries.empty()) return false;
    const auto& entries=it->second.entries;
    auto& value=settings.files[k];
    const auto found=std::find_if(entries.begin(),entries.end(),[&](const auto& item){return item.first==value;});
    const auto count=entries.size()+1;
    const auto current=found==entries.end()?0:static_cast<std::size_t>(found-entries.begin())+1;
    const auto next=(current+(previous?count-1:1))%count;
    value=next?entries[next-1].first:std::string{};
    return true;
}
inline std::wstring Ps2UsbEndpointLabel(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game,const Ps2UsbEndpoints& catalogue,std::size_t k,bool pt) {
    const auto it=catalogue.find(k);
    if(it==catalogue.end() || it->second.status==-2) return pt?L"Não aplicável":L"Not applicable";
    if(it->second.status<0) return pt?L"Catálogo indisponível":L"Catalogue unavailable";
    if(it->second.entries.empty()) return pt?L"Nenhum dispositivo":L"No devices";
    const auto value=Ps2EffectiveUsbEndpoint(current,global,per_game,k);
    if(value.empty()) return pt?L"Padrão do dispositivo":L"Device default";
    const auto& entries=it->second.entries;
    const auto found=std::find_if(entries.begin(),entries.end(),[&](const auto& item){return item.first==value;});
    return found==entries.end()?(pt?L"Indisponível":L"Unavailable"):found->second;
}
inline std::vector<int> Ps2UsbBindingChoices(int kind) {
    std::vector<int> choices{-1,24};
    if(kind==1) {for(int i=0;i<24;++i) choices.push_back(i);}
    else if(kind==2) {choices.push_back(6);choices.push_back(7);for(int i=25;i<=28;++i) choices.push_back(i);}
    else if(kind==3) {choices.push_back(29);choices.push_back(30);}

    return choices;
}
inline int Ps2UsbBindingChoice(std::string_view token,const Ps2UsbBindingInfo& info) {
    if(!token.starts_with(info.identity)) return -1;
    token.remove_prefix(info.identity.size());
    int n=-1;const auto parsed=std::from_chars(token.data(),token.data()+token.size(),n);
    if(parsed.ec!=std::errc{}||parsed.ptr!=token.data()+token.size()) return -1;
    const auto choices=Ps2UsbBindingChoices(info.kind);
    return std::find(choices.begin(),choices.end(),n)!=choices.end()?n:-1;
}
inline bool CyclePs2UsbBinding(Ps2GraphicsSettings& settings,const Ps2UsbBindings& catalogue,std::size_t k,bool previous) {
    const auto it=catalogue.find(k);
    if(it==catalogue.end() || it->second.kind==6) return false;
    const auto& info=it->second;
    const auto choices=Ps2UsbBindingChoices(info.kind);
    const auto found=std::find(choices.begin(),choices.end(),Ps2UsbBindingChoice(settings.files[k],info));
    const auto current=static_cast<std::size_t>(found-choices.begin());
    const auto choice=choices[(current+(previous?choices.size()-1:1))%choices.size()];
    settings.files[k]=choice<0?std::string{}:info.identity+std::to_string(choice);
    return true;
}
inline std::wstring Ps2UsbBindingLabel(const Ps2GraphicsSettings& current,const Ps2GraphicsSettings& global,bool per_game,const Ps2UsbBindings& catalogue,std::size_t k,bool pt) {
    const auto it=catalogue.find(k);
    if(it==catalogue.end()) return L"—";
    const auto& info=it->second;
    if(info.kind==6) return pt?L"Não suportado pelo backend":L"Unsupported by backend";
    int choice=Ps2UsbBindingChoice(current.files[k],info);
    if(choice<0 && per_game) choice=Ps2UsbBindingChoice(global.files[k],info);
    if(choice<0) return pt?L"Automático / atual":L"Automatic / current";
    if(choice==24) return pt?L"Desativado":L"Disabled";
    constexpr std::array names{L"A",L"B",L"X",L"Y",L"LB",L"RB",L"LT",L"RT",L"LS",L"RS",L"View",L"Menu",L"D-pad ↑",L"D-pad ↓",L"D-pad ←",L"D-pad →",L"LS ↑",L"LS ↓",L"LS ←",L"LS →",L"RS ↑",L"RS ↓",L"RS ←",L"RS →"};
    if(choice==31) return pt?L"Mouse (movimento)":L"Mouse (movement)";
    if(choice==32) return pt?L"Teclado físico":L"Physical keyboard";
    if(choice>=33 && choice<=35) {
        constexpr std::array br{L"Mouse esquerdo",L"Mouse direito",L"Mouse central"};
        constexpr std::array en{L"Left mouse",L"Right mouse",L"Middle mouse"};
        return (pt?br:en)[choice-33];
    }
    constexpr std::array other{L"LS X",L"LS Y",L"RS X",L"RS Y",L"Large motor",L"Small motor"};
    return choice<24?names[choice]:other[choice-25];
}
inline bool CyclePs2UsbSubtype(Ps2GraphicsSettings& current, const Ps2GraphicsSettings& global,
                               bool per_game, const Ps2UsbCatalogue& catalogue, std::size_t index, bool previous) {
    const int type=Ps2EffectiveUsbType(current,global,per_game,index);
    if(type<0 || type>=static_cast<int>(catalogue.subtypes.size()) || !catalogue.available[type]) return false;
    const int count=static_cast<int>(catalogue.subtypes[type].size());
    auto& value=current.values[index];
    if(count==0) {value=-1;return true;}
    const int position=value>=0 && value<count?value+1:0;
    value=(position+(previous?count:1))%(count+1)-1;
    return true;
}
inline std::wstring Ps2UsbSubtypeLabel(const Ps2GraphicsSettings& current, const Ps2GraphicsSettings& global,
                                      bool per_game, const Ps2UsbCatalogue& catalogue, std::size_t index, bool pt) {
    const int type=Ps2EffectiveUsbType(current,global,per_game,index);
    if(type<0) return pt?L"Selecione o dispositivo":L"Select device first";
    if(type>=static_cast<int>(catalogue.subtypes.size()) || !catalogue.available[type])
        return pt?L"Motor indisponível":L"Engine unavailable";
    const auto& labels=catalogue.subtypes[type];
    if(labels.empty()) return pt?L"Sem subtipos":L"No subtypes";
    const int value=current.values[index];
    if(value<0) {
        const auto device_row=Ps2UsbRow(index,Ps2Value::UsbDevice);
        // A per-game device override cannot inherit the subtype of a different device.
        if(per_game && device_row<Ps2Rows.size() && global.values[device_row]==type) {
            const auto inherited=global.values[index];
            if(inherited>=0 && static_cast<std::size_t>(inherited)<labels.size())
                return labels[inherited]+L" (global)";
            if(inherited>=0) return pt?L"Global inválido · padrão":L"Invalid global · default";
        }
        return pt?L"Padrão do motor":L"Engine default";
    }
    if(static_cast<std::size_t>(value)>=labels.size()) return pt?L"Inválido · ajustar":L"Invalid · change";
    return labels[value];
}
inline Ps2GraphicsSettings MergePs2Settings(Ps2GraphicsSettings base, const Ps2GraphicsSettings& game) {
    const auto audio_backend=Ps2AudioRow("Backend"),audio_driver=Ps2AudioRow("Driver"),audio_device=Ps2AudioRow("Device");
    if(audio_backend<Ps2Rows.size() && audio_driver<Ps2Rows.size() && audio_device<Ps2Rows.size()) {
        if(game.values[audio_backend]>=0 && game.values[audio_backend]!=base.values[audio_backend]) {
            base.files[audio_driver]="default"; base.files[audio_device]="default";
        }
        if(!game.files[audio_driver].empty() && game.files[audio_driver]!=base.files[audio_driver]) base.files[audio_device]="default";
    }
    // Endpoints belong to the native device/subtype, not just a USB port.
    for(std::size_t k=0;k<Ps2Rows.size();++k) {
        if(Ps2Rows[k].type!=Ps2Value::UsbEndpoint && Ps2Rows[k].type!=Ps2Value::UsbBinding) continue;
        if(Ps2EffectiveUsbType(game,base,true,k)!=Ps2EffectiveUsbType(base,base,false,k) ||
           Ps2EffectiveUsbSubtype(game,base,true,k)!=Ps2EffectiveUsbSubtype(base,base,false,k)) base.files[k].clear();
    }
    // Subtype indices belong to one device, never inherit an unrelated type's subtype.
    for (std::size_t k=0; k<Ps2Rows.size(); ++k) {
        if(Ps2Rows[k].type!=Ps2Value::UsbDevice || game.values[k]<0 || game.values[k]==base.values[k]) continue;
        const auto sub=Ps2UsbRow(k,Ps2Value::UsbSubtype);
        if(sub<Ps2Rows.size()) base.values[sub]=-1;
    }
    for (std::size_t k=0; k<Ps2Rows.size(); ++k) {
        if (game.values[k] >= Ps2Rows[k].min && game.values[k] <= Ps2Rows[k].max) base.values[k] = game.values[k];
        if (!game.files[k].empty()) base.files[k] = game.files[k];
    }
    return base;
}
inline void CyclePs2Setting(Ps2GraphicsSettings& settings, std::size_t index, bool previous) {
    if (index >= Ps2Rows.size()) return;
    const auto& row = Ps2Rows[index];
    if (row.type == Ps2Value::File || row.type == Ps2Value::AudioEndpoint || row.type == Ps2Value::UsbEndpoint || row.type == Ps2Value::UsbBinding || row.type == Ps2Value::MacroBank || row.type == Ps2Value::CreateCard || row.type == Ps2Value::CreateHdd || row.type == Ps2Value::BackupCard) return;
    auto& value = settings.values[index];
    if (value < row.min || value > row.max) value = previous ? row.max : row.min;
    else if (previous) value = value == row.min ? -1 : (value - row.step < row.min ? row.min : value-row.step);
    else value = value == row.max ? -1 : (value + row.step > row.max ? row.max : value+row.step);
}
inline void CyclePs2File(Ps2GraphicsSettings& settings, std::size_t index, const std::vector<std::string>& candidates, bool previous) {
    if (index >= Ps2Rows.size() || Ps2Rows[index].type != Ps2Value::File) return;
    auto& file = settings.files[index];
    const auto found = std::find(candidates.begin(), candidates.end(), file);
    const std::size_t count = candidates.size()+1;
    const std::size_t current = found == candidates.end() ? 0 : static_cast<std::size_t>(found-candidates.begin())+1;
    const std::size_t next = (current + (previous ? count-1 : 1)) % count;
    file = next == 0 ? std::string{} : candidates[next-1];
}
// Arara balanced Xbox Series S / modern TV profile. Applied only to unset
// settings, before per-game overrides. This is an explicit compatibility-first
// policy, not a claim about the native engine's unobserved default values.
inline constexpr struct Ps2InitialChoice { std::string_view section,key; int value; } Ps2InitialChoices[]{
    {"Graphics","Resolution",3}, {"Graphics","Aspect",2}, // 1080p, 16:9
    {"Graphics","Vsync",1}, {"Graphics","Widescreen",1}, {"Graphics","NoInterlace",0},
    {"Graphics","TextureFilter",2}, {"Graphics","Anisotropy",3}, // The "Quality · 3x" profile.
    {"Graphics","IntegerScale",0}, {"Graphics","FXAA",0},
    {"Graphics","PresentFilter",2}, {"Graphics","Deinterlace",0},
    {"Graphics","CAS",0}, {"Graphics","CASSharpness",50},
    // Notices where the other engines put theirs, and the performance numbers out of their way.
    {"Graphics","OsdMessagesPos",3}, {"Graphics","OsdPerformancePos",1}, {"Graphics","OsdMargin",24},
    {"Audio","Volume",100}, {"Audio","FastVolume",100}, {"Audio","Mute",0},
    {"Audio","Buffer",100}, {"Audio","MinimalLatency",0}, {"Audio","OutputLatency",50},
    {"Audio","Sync",1}, {"Audio","Expansion",0},
    {"Controls","ControllerType",1}, {"Controls","Deadzone",10},
    {"Controls","VibrationLarge",100}, {"Controls","VibrationSmall",100},
    {"Controls","P2_ControllerType",1}, {"Controls","P2_Deadzone",10},
    {"Controls","P2_VibrationLarge",100}, {"Controls","P2_VibrationSmall",100},
    {"Controls","Multitap1",0}, {"Controls","Multitap2",0},
    {"System","FastBoot",1}, {"System","FastForwardBoot",0},
    {"System","GameFixes",1}, {"System","Patches",1}, {"System","Cheats",0},
    // The engine turns MTVU on by itself from three cores up; off, demanding scenes stutter.
    {"System","MTVU",1}, {"System","FastCDVD",0},
    // The game runs 0.1% faster, at the screen's own rate, and each frame waits for it: without this a
    // frame is shown twice every few seconds. Screens that are not near 60 Hz keep the usual timing.
    {"Graphics","SyncToHostRefreshRate",1}, {"Graphics","UseVSyncForTiming",1}, {"Graphics","SkipDuplicate",0},
    {"Saves","SaveOnShutdown",1}, {"Saves","ResumeOnBoot",0},
    {"Saves","CompressionType",2}, {"Saves","CompressionLevel",1},
    {"Saves","Slot1",1}, {"Saves","Slot2",0}
};
static_assert([]{
    for(const auto& choice:Ps2InitialChoices){
        bool found=false;
        for(const auto& row:Ps2Rows)
            if(choice.section==row.section&&choice.key==row.key){
                if(choice.value<row.min||choice.value>row.max||row.type==Ps2Value::File)return false;
                found=true;break;
            }
        if(!found)return false;
    }
    return true;
}());
inline Ps2GraphicsSettings ApplyPs2InitialChoices(Ps2GraphicsSettings settings) {
    for(std::size_t k=0;k<Ps2Rows.size();++k){
        if(settings.values[k]>=0)continue;
        for(const auto& choice:Ps2InitialChoices)
            if(choice.section==Ps2Rows[k].section&&choice.key==Ps2Rows[k].key){
                settings.values[k]=choice.value;break;
            }
    }
    return settings;
}
// These profiles change only image-quality controls. Aspect ratio, widescreen
// patches, timings, BIOS, cards and every per-game override remain untouched.
struct Ps2ImageProfileChoice { std::string_view key; std::array<int,4> values; };
inline constexpr Ps2ImageProfileChoice Ps2ImageProfileChoices[]{
    {"Resolution",{1,2,3,6}},
    {"TextureFilter",{2,2,2,2}},
    {"Anisotropy",{0,2,3,3}},
    {"PresentFilter",{1,1,2,2}},
    {"FXAA",{0,0,0,0}},
    {"CAS",{0,0,0,0}},
    {"CASSharpness",{50,50,50,50}}
};
constexpr std::size_t Ps2ImageProfileIndex(std::string_view key){
    for(std::size_t k=0;k<Ps2Rows.size();++k)
        if(std::string_view(Ps2Rows[k].section)=="Graphics"&&key==Ps2Rows[k].key)return k;
    return Ps2Rows.size();
}
static_assert([]{
    for(const auto& choice:Ps2ImageProfileChoices){
        const auto k=Ps2ImageProfileIndex(choice.key);
        if(k==Ps2Rows.size())return false;
        for(const auto value:choice.values)
            if(value<Ps2Rows[k].min||value>Ps2Rows[k].max)return false;
    }
    return true;
}());
inline int DetectPs2ImageProfile(const Ps2GraphicsSettings& settings){
    const auto effective=ApplyPs2InitialChoices(settings);
    for(int profile=0;profile<4;++profile){
        bool matches=true;
        for(const auto& choice:Ps2ImageProfileChoices)
            if(effective.values[Ps2ImageProfileIndex(choice.key)]!=choice.values[profile]){matches=false;break;}
        if(matches)return profile;
    }
    return -1;
}
inline unsigned NextPs2ImageProfile(const Ps2GraphicsSettings& settings,bool previous){
    const int current=DetectPs2ImageProfile(settings);
    return current<0?1u:static_cast<unsigned>((current+(previous?3:1))%4);
}
inline std::wstring_view Ps2ImageProfileLabel(int profile,bool pt,bool es=false){
    constexpr std::array br{L"Desempenho · 1x",L"Equilíbrio · 2x",L"Qualidade · 3x",L"4K · 6x"};
    constexpr std::array en{L"Performance · 1x",L"Balanced · 2x",L"Quality · 3x",L"4K · 6x"};
    constexpr std::array spanish{L"Rendimiento · 1x",L"Equilibrado · 2x",L"Calidad · 3x",L"4K · 6x"};
    if(profile<0||profile>3)return pt?L"Personalizado":es?L"Personalizado":L"Custom";
    return (pt?br:es?spanish:en)[static_cast<std::size_t>(profile)];
}

inline void CyclePs2GlobalChoice(Ps2GraphicsSettings& settings,std::size_t k,bool previous) {
    if(k>=Ps2Rows.size())return;
    const auto& row=Ps2Rows[k];
    const auto initial=std::find_if(std::begin(Ps2InitialChoices),std::end(Ps2InitialChoices),
        [&](const auto& choice){return choice.section==row.section&&choice.key==row.key;});
    if(initial!=std::end(Ps2InitialChoices)&&settings.values[k]<0)settings.values[k]=initial->value;
    CyclePs2Setting(settings,k,previous);
    if(initial!=std::end(Ps2InitialChoices)&&settings.values[k]<0)settings.values[k]=previous?row.max:row.min;
}

inline std::wstring Ps2SettingLabel(std::size_t index, int value, bool pt) {
    if(index>=Ps2Rows.size()) return {};
    const auto& row = Ps2Rows[index];
    if (value < row.min || value > row.max) return pt ? L"Padrão do motor":L"Engine default";
    switch (row.type) {
    case Ps2Value::Toggle: return value ? (pt ? L"Ativado" : L"On") : (pt ? L"Desativado" : L"Off");
    case Ps2Value::Resolution: return std::to_wstring(value) + L"x";
    case Ps2Value::Percent: return std::to_wstring(value) + L"%";
    case Ps2Value::TenthsPercent: return std::to_wstring(value/10)+(pt?L",":L".")+std::to_wstring(value%10)+L"%";
    case Ps2Value::Milliseconds: return std::to_wstring(value) + L" ms";
    case Ps2Value::File: case Ps2Value::AudioEndpoint: case Ps2Value::UsbEndpoint: case Ps2Value::UsbBinding: return {};
    case Ps2Value::BackupCard: return {};
    case Ps2Value::ShotSize: { constexpr std::array a{L"Display corrected",L"Internal corrected",L"Internal uncorrected"}; constexpr std::array b{L"Tela corrigida",L"Interna corrigida",L"Interna sem correção"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::ShotFormat: { constexpr std::array a{L"PNG",L"JPEG",L"WebP"}; constexpr std::array b{L"PNG",L"JPEG",L"WebP"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::SpriteLevel: { constexpr std::array a{L"Sprites",L"Sprites/triangles",L"Blended sprites/triangles"}; constexpr std::array b{L"Sprites",L"Sprites/triângulos",L"Sprites/triângulos com blending"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::ClutMode: { constexpr std::array a{L"Off",L"Normal",L"Aggressive"}; constexpr std::array b{L"Desativado",L"Normal",L"Agressivo"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::GpuClut: { constexpr std::array a{L"Off",L"Exact match",L"Inside target"}; constexpr std::array b{L"Desativado",L"Exato",L"Dentro do alvo"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::AutoFlush: { constexpr std::array a{L"Off",L"Sprites",L"All primitives"}; constexpr std::array b{L"Desativado",L"Sprites",L"Todos"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::InsideRt: { constexpr std::array a{L"Off",L"Inside target",L"Merge targets"}; constexpr std::array b{L"Desativado",L"Dentro do alvo",L"Combinar alvos"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::DepthLimit: { constexpr std::array a{L"Off",L"Upper bits",L"Lower bits"}; constexpr std::array b{L"Desativado",L"Bits superiores",L"Bits inferiores"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::RoundSprite: { constexpr std::array a{L"Off",L"Half",L"Full"}; constexpr std::array b{L"Desativado",L"Meio",L"Completo"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::DirtyBilinear: { constexpr std::array a{L"Auto",L"Bilinear",L"Nearest"}; constexpr std::array b{L"Automático",L"Bilinear",L"Vizinho próximo"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::HalfPixel: { constexpr std::array a{L"Off",L"Vertex",L"Texture",L"Aggressive texture",L"Native",L"Native with offset"}; constexpr std::array b{L"Desativado",L"Vértice",L"Textura",L"Textura agressiva",L"Nativo",L"Nativo com deslocamento"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::NativeScale: { constexpr std::array a{L"Off",L"Normal",L"Aggressive",L"Normal maintain upscale",L"Aggressive maintain upscale"}; constexpr std::array b{L"Desativado",L"Normal",L"Agressivo",L"Normal com upscale",L"Agressivo com upscale"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::TvShader: { constexpr std::array a{L"None",L"Scanline",L"Diagonal",L"Triangular",L"Wave",L"Lottes CRT",L"4xRGSS",L"NxAGSS"}; constexpr std::array b{L"Nenhum",L"Scanline",L"Diagonal",L"Triangular",L"Wave",L"Lottes CRT",L"4xRGSS",L"NxAGSS"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::HwDownload: { constexpr std::array a{L"Accurate",L"Accurate force full",L"Disable readbacks",L"Unsynchronized",L"Disabled"}; constexpr std::array b{L"Preciso",L"Preciso completo",L"Sem readback",L"Sem sincronização",L"Desativado"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::GsCompression: { constexpr std::array a{L"Uncompressed",L"LZMA",L"Zstandard"}; constexpr std::array b{L"Sem compressão",L"LZMA",L"Zstandard"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::TriFilter: { constexpr std::array a{L"Auto",L"Off",L"PS2",L"Forced"}; constexpr std::array b{L"Automático",L"Desativado",L"PS2",L"Forçado"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::Alignment: { constexpr std::array a{L"Top left",L"Top center",L"Top right",L"Center left",L"Center",L"Center right",L"Bottom left",L"Bottom center",L"Bottom right"}; constexpr std::array b{L"Superior esquerdo",L"Superior centro",L"Superior direito",L"Centro esquerdo",L"Centro",L"Centro direito",L"Inferior esquerdo",L"Inferior centro",L"Inferior direito"}; return (pt ? b : a)[static_cast<std::size_t>(value)]; }
    case Ps2Value::OsdPosition: {
        constexpr std::array en{L"None",L"Top left",L"Top center",L"Top right",L"Center left",L"Center",L"Center right",L"Bottom left",L"Bottom center",L"Bottom right"};
        constexpr std::array br{L"Nenhum",L"Superior esquerdo",L"Superior centro",L"Superior direito",L"Centro esquerdo",L"Centro",L"Centro direito",L"Inferior esquerdo",L"Inferior centro",L"Inferior direito"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Pixels: return std::to_wstring(value)+L" px";
    case Ps2Value::Seconds: return std::to_wstring(value)+L" s";
    case Ps2Value::SignedOffset: return std::to_wstring(value-4096);
    case Ps2Value::Integer:
    case Ps2Value::Octet: return std::to_wstring(value);
    case Ps2Value::DnsMode: {
        constexpr std::array en{L"Manual",L"Auto",L"Internal"};
        constexpr std::array br{L"Manual",L"Automático",L"Interno"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::CreateHdd: {
        constexpr std::array sizes{40,80,120,250,500,1000};
        return std::to_wstring(sizes[static_cast<std::size_t>(value)]) + L" GiB";
    }
    case Ps2Value::CreateCard: {
        constexpr std::array en{L"PS2 8 MB",L"PS2 16 MB",L"PS2 32 MB",L"PS2 64 MB",L"PS1 128 KB",L"Folder"};
        constexpr std::array br{L"PS2 8 MB",L"PS2 16 MB",L"PS2 32 MB",L"PS2 64 MB",L"PS1 128 KB",L"Pasta"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::MacroBank: return value == 0 ? (pt ? L"Botões e ajustes" : L"Bindings and settings") : L"Macro " + std::to_wstring(value);
    case Ps2Value::UsbDevice: {
        constexpr std::array en{L"Not connected",L"Wheel / gamepad",L"Mass storage",L"Microphone",L"Logitech headset",L"Keyboard",L"Mouse",L"Rock Band drums",L"Buzz controllers",L"EyeToy",L"Trance vibrator",L"Sega microphone",L"Printer",L"Keyboardmania",L"GunCon 2",L"DJ turntable",L"Gametrak",L"RealPlay",L"Train controller"};
        constexpr std::array br{L"Desconectado",L"Volante / controle",L"Armazenamento",L"Microfone",L"Headset Logitech",L"Teclado",L"Mouse",L"Bateria Rock Band",L"Controles Buzz",L"EyeToy",L"Trance vibrator",L"Microfone Sega",L"Impressora",L"Keyboardmania",L"GunCon 2",L"DJ turntable",L"Gametrak",L"RealPlay",L"Controle de trem"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::UsbSubtype: return std::to_wstring(value);
    case Ps2Value::Frames: return value == 0 ? (pt ? L"Desativado" : L"Off") : std::to_wstring(value) + (pt ? L" quadros" : L" frames");
    case Ps2Value::Hotkey: {
        if (value == 0) return pt ? L"Desativado" : L"Off";
        if (value <= 24)
            return std::wstring{value <= 12 ? L"Ctrl + F" : L"Shift + F"} + std::to_wstring((value-1)%12+1);
        constexpr std::array buttons{L"A",L"B",L"X",L"Y",L"LB",L"RB",L"LS",L"RS",L"D-pad ↑",L"D-pad ↓",L"D-pad ←",L"D-pad →"};
        return std::wstring{L"View + "} + buttons[static_cast<std::size_t>(value-25)];
    }
    case Ps2Value::MacroTarget: {
        constexpr std::array names{L"Cross",L"Circle",L"Square",L"Triangle",L"L1",L"R1",L"L2",L"R2",L"L3",L"R3",L"Select",L"Start",L"Up",L"Down",L"Left",L"Right",L"L stick ↑",L"L stick ↓",L"L stick ←",L"L stick →",L"R stick ↑",L"R stick ↓",L"R stick ←",L"R stick →"};
        return value == 24 ? (pt ? L"Nenhum" : L"None") : names[static_cast<std::size_t>(value)];
    }
    case Ps2Value::MacroTrigger:
        if (value == 24) return pt ? L"Desativado" : L"Off";
        [[fallthrough]];
    case Ps2Value::Binding: {
        if (value == 24) return pt ? L"Desativado" : L"Off";
        constexpr std::array names{L"A",L"B",L"X",L"Y",L"LB",L"RB",L"LT",L"RT",L"LS",L"RS",L"View",L"Menu",L"D-pad ↑",L"D-pad ↓",L"D-pad ←",L"D-pad →",L"LS ↑",L"LS ↓",L"LS ←",L"LS →",L"RS ↑",L"RS ↓",L"RS ←",L"RS →"};
        return names[static_cast<std::size_t>(value)];
    }
    case Ps2Value::TextureFilter: {
        constexpr std::array en{L"Nearest",L"Forced bilinear",L"PS2",L"Forced except sprites"};
        constexpr std::array br{L"Vizinho mais próximo",L"Bilinear forçado",L"PS2",L"Forçado exceto sprites"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::PresentFilter: {
        constexpr std::array en{L"Off",L"Smooth bilinear",L"Sharp bilinear"};
        constexpr std::array br{L"Desativado",L"Bilinear suave",L"Bilinear nítido"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Deinterlace: {
        constexpr std::array en{L"Auto",L"None",L"Weave TFF",L"Weave BFF",L"Bob TFF",L"Bob BFF",L"Blend TFF",L"Blend BFF",L"Adaptive TFF",L"Adaptive BFF"};
        constexpr std::array br{L"Automático",L"Nenhum",L"Weave TFF",L"Weave BFF",L"Bob TFF",L"Bob BFF",L"Blend TFF",L"Blend BFF",L"Adaptativo TFF",L"Adaptativo BFF"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Dither: {
        constexpr std::array en{L"Off",L"Scaled",L"Unscaled",L"Force 32-bit"};
        constexpr std::array br{L"Desativado",L"Com escala",L"Sem escala",L"Forçar 32 bits"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::BlendAccuracy: {
        constexpr std::array en{L"Minimum",L"Basic",L"Medium",L"High",L"Full",L"Maximum"};
        constexpr std::array br{L"Mínima",L"Básica",L"Média",L"Alta",L"Completa",L"Máxima"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::TexturePreload: {
        constexpr std::array en{L"None",L"Partial",L"Full"};
        constexpr std::array br{L"Nenhum",L"Parcial",L"Completo"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::CAS: {
        constexpr std::array en{L"Off",L"Sharpen",L"Sharpen and resize"};
        constexpr std::array br{L"Desativado",L"Nitidez",L"Nitidez e redimensionar"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Anisotropy: {
        constexpr std::array en{L"Off",L"2x",L"4x",L"8x",L"16x"};
        constexpr std::array br{L"Desativado",L"2x",L"4x",L"8x",L"16x"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::AudioBackend: {
        constexpr std::array en{L"Null (no output)",L"Cubeb",L"SDL"};
        constexpr std::array br{L"Nulo (sem saída)",L"Cubeb",L"SDL"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::AudioBlock: return std::to_wstring(128 << value);
    case Ps2Value::AudioSignedPercent: return std::to_wstring(value-100)+L"%";
    case Ps2Value::AudioSync: {
        constexpr std::array en{L"Disabled",L"Time stretch"};
        constexpr std::array br{L"Desativado",L"Time stretch"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::AudioExpansion: {
        constexpr std::array en{L"Stereo",L"Stereo + LFE",L"Quadraphonic",L"Quad + LFE",L"5.1 surround",L"7.1 surround"};
        constexpr std::array br{L"Estéreo",L"Estéreo + LFE",L"Quadrifônico",L"Quad + LFE",L"Surround 5.1",L"Surround 7.1"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::EERate: {
        constexpr std::array en{L"50%",L"60%",L"75%",L"100%",L"130%",L"180%",L"300%"};
        constexpr std::array br{L"50%",L"60%",L"75%",L"100%",L"130%",L"180%",L"300%"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::EESkip: {
        constexpr std::array en{L"Normal",L"Mild",L"Moderate",L"Maximum"};
        constexpr std::array br{L"Normal",L"Leve",L"Moderado",L"Máximo"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Speed: {
        constexpr std::array en{L"5%",L"10%",L"25%",L"50%",L"75%",L"90%",L"100%",L"110%",L"120%",L"150%",L"175%",L"200%",L"300%",L"400%",L"500%",L"1000%"};
        constexpr std::array br{L"5%",L"10%",L"25%",L"50%",L"75%",L"90%",L"100%",L"110%",L"120%",L"150%",L"175%",L"200%",L"300%",L"400%",L"500%",L"1000%"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::ControllerType: {
        constexpr std::array en{L"Disconnected",L"DualShock 2"};
        constexpr std::array br{L"Desconectado",L"DualShock 2"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Rounding: {
        constexpr std::array en{L"Nearest",L"Negative",L"Positive",L"Chop/zero"};
        constexpr std::array br{L"Mais próximo",L"Negativo",L"Positivo",L"Truncar/zero"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::CompressionType: {
        constexpr std::array en{L"Uncompressed",L"Deflate",L"Zstandard"};
        constexpr std::array br{L"Sem compressão",L"Deflate",L"Zstandard"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::CompressionLevel: {
        constexpr std::array en{L"Low",L"Medium",L"High",L"Very high"};
        constexpr std::array br{L"Baixo",L"Médio",L"Alto",L"Muito alto"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::RtcYear: return std::to_wstring(2000+value);
    case Ps2Value::WheelDamping: {
        constexpr std::array en{L"Off",L"Low",L"Medium",L"High"};
        constexpr std::array br{L"Desativado",L"Baixo",L"Médio",L"Alto"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::FmvAspect: {
        constexpr std::array en{L"Off",L"Auto 4:3/3:2",L"4:3",L"16:9",L"10:7"};
        constexpr std::array br{L"Desativado",L"Automático 4:3/3:2",L"4:3",L"16:9",L"10:7"};
        return (pt ? br : en)[static_cast<std::size_t>(value)];
    }
    case Ps2Value::Aspect: {
        constexpr std::array labels{L"Original", L"4:3", L"16:9", L"Stretch", L"10:7", L"Auto (display)"};
        if(pt&&value==3)return L"Esticar";
        if(pt&&value==5)return L"Automático (tela)";
        return labels[static_cast<std::size_t>(value)];
    }
    }
    return {};
}
} // namespace Jadyx
