#pragma once
#include <JuceHeader.h>

// Textos de la interfaz en ingles / espanol (UTF-8; el CMake compila con /utf-8).
// X(id, ingles, espanol)
#define DL_STRINGS(X) \
 X(BtnKit,        "GENRE KIT", "KIT DE GÉNERO") \
 X(BtnClear,      "CLEAR", "LIMPIAR") \
 X(BtnExport,     "EXPORT", "EXPORTAR") \
 X(BtnGen,        "GENERATE 3", "GENERAR 3") \
 X(BtnAuto,       "AUTO MASTER", "MASTER AUTO") \
 X(BtnSend,       "SEND", "ENVIAR") \
 X(BtnPlay,       "PLAY", "OÍR") \
 X(BtnUse,        "USE", "USAR") \
 X(BtnNope,       "NOPE", "NO") \
 X(TitleKit,      "KIT", "KIT") \
 X(TitlePattern,  "PATTERN  -  click to edit", "PATRÓN  -  clic para editar") \
 X(TitleAI,       "AI GROOVE", "RITMO IA") \
 X(Creativity,    "CREATIVITY", "CREATIVIDAD") \
 X(TitleMaster,   "MASTER  (EQ - compressor - saturation - width - delay - reverb - limiter)", "MASTER  (EQ - compresor - saturación - ancho - delay - reverb - limitador)") \
 X(DropHint,      "Drop your samples (or a whole kit folder) here\nor press GENRE KIT", "Arrastra aquí tus samples (o una carpeta de kit)\no pulsa KIT DE GÉNERO") \
 X(PressGen,      "press GENERATE", "pulsa GENERAR") \
 X(GridEmpty,     "The pattern grid shows the parts you add", "La cuadrícula muestra las partes que agregues") \
 X(ChatHint,      "Tell me how it should sound...", "Dime cómo debe sonar...") \
 X(Greeting,      "Hi {0}! I'm the DRUMLAB mixing assistant. Tell me how you want the master to sound (try 'brighter', 'more punch', 'lofi', 'wider') or type 'help'. I run 100% on your PC.", "¡Hola {0}! Soy el asistente de mezcla de DRUMLAB. Dime cómo quieres que suene el master (prueba 'más brillante', 'más punch', 'lofi', 'más ancho') o escribe 'ayuda'. Funciono 100% en tu PC.") \
 X(Learning,      "Learning genres... {0}%  (first launch only, a few seconds)", "Aprendiendo géneros... {0}%  (solo la primera vez, unos segundos)") \
 X(NNReady,       "Neural net ready  -  {0} votes learned from you", "Red neuronal lista  -  {0} votos aprendidos de ti") \
 X(OptA,          "A   STRAIGHT", "A   RECTO") \
 X(OptB,          "B   GROOVE", "B   GROOVE") \
 X(OptC,          "C   BUSY", "C   CARGADO") \
 X(MsgKitSynth,   "Synthesised {0} kit - press again for a new variation", "Kit {0} sintetizado - pulsa de nuevo para otra variación") \
 X(MsgKitCleared, "Kit cleared - drop your own samples", "Kit vacío - arrastra tus propios samples") \
 X(MsgAnalysing,  "Analysing your pattern...", "Analizando tu patrón...") \
 X(MsgNeedSamples,"Add samples first: drop files on the window or press GENRE KIT", "Primero agrega samples: arrastra archivos a la ventana o pulsa KIT DE GÉNERO") \
 X(MsgOptions,    "3 new options - press PLAY to listen, USE the one you like, NOPE the ones you don't", "3 opciones nuevas - pulsa OÍR para escuchar, USAR la que te guste, NO las que no") \
 X(MsgUsed,       "Option {0} is now your pattern - the AI learned your groove ({1} votes)", "La opción {0} es ahora tu patrón - la IA aprendió tu groove ({1} votos)") \
 X(MsgNope,       "Noted - here is a new version of that option", "Anotado - aquí tienes una versión nueva de esa opción") \
 X(MsgAssigned,   "{0} <- {1}", "{0} <- {1}") \
 X(WhichPart,     "Which part is \"{0}\"?", "¿Qué parte es \"{0}\"?") \
 X(MsgDropped,    "{0} samples assigned by file / folder name", "{0} samples asignados por nombre de archivo / carpeta") \
 X(MsgNoAudio,    "No audio files found in what you dropped", "No encontré archivos de audio en lo que arrastraste") \
 X(MsgNothing,    "Nothing to export - add samples first", "Nada que exportar - agrega samples primero") \
 X(MsgStill,      "Still rendering, please wait...", "Todavía renderizando, espera...") \
 X(MsgRendering,  "Rendering {0}{1}...", "Renderizando {0}{1}...") \
 X(Bar,           "bar", "compás") \
 X(Bars,          "bars", "compases") \
 X(AsStems,       " as stems", " como stems") \
 X(MenuLength,    "Length", "Duración") \
 X(MenuFull,      "Full track WAV (with master)...", "Track completo WAV (con master)...") \
 X(MenuStems,     "Stems - one WAV per drum part...", "Stems - un WAV por parte de la batería...") \
 X(MenuSendFull,  "Send full track to FL Studio (drag)", "Enviar track completo a FL Studio (arrastrar)") \
 X(MenuSendStems, "Send stems to FL Studio (drag)", "Enviar stems a FL Studio (arrastrar)") \
 X(MsgLen,        "Export length: {0} bars", "Duración de exportación: {0} compases") \
 X(SaveFull,      "Save full track", "Guardar track completo") \
 X(ChooseFolder,  "Choose a folder for the stems", "Elige una carpeta para los stems") \
 X(SelectSample,  "Select a sample for {0}", "Elige un sample para {0}") \
 X(MsgDrag,       "  -  drag the pad into the FL Studio playlist", "  -  arrastra el cuadro al playlist de FL Studio") \
 X(MsgMaster,     "Auto master applied for {0}", "Master automático aplicado para {0}") \
 X(ChatMaster,    "I analysed your pattern and set an automatic master for {0}. If you want it different, just tell me.", "Analicé tu patrón y puse un master automático para {0}. Si lo quieres distinto, solo dímelo.") \
 X(MsgRemoved,    "{0} removed", "{0} quitado") \
 X(HostBpm,       "HOST  {0} BPM", "HOST  {0} BPM") \
 X(NoHost,        "no host tempo (120 BPM)", "sin tempo del host (120 BPM)") \
 X(MenuSize,      "Window size", "Tamaño de ventana") \
 X(MenuProfile,   "Profile / language...", "Perfil / idioma...") \
 X(IntroSub,      "AI DRUM LABORATORY", "LABORATORIO DE BATERÍA CON IA") \
 X(IntroBoot1,    "> INITIALISING NEURAL CORE ............ OK", "> INICIANDO NÚCLEO NEURONAL ............ OK") \
 X(IntroBoot2,    "> LOADING GROOVE MEMORY  [10 GENRES] ... OK", "> CARGANDO MEMORIA DE GROOVES  [10 GÉNEROS] ... OK") \
 X(IntroBoot3,    "> CALIBRATING DRUM ENGINE ............. OK", "> CALIBRANDO MOTOR DE BATERÍA ............. OK") \
 X(IntroBoot4,    "> IDENTIFY OPERATOR", "> IDENTIFICA AL OPERADOR") \
 X(IntroName,     "OPERATOR NAME", "TU NOMBRE") \
 X(IntroNameHint, "type your name...", "escribe tu nombre...") \
 X(IntroGenre,    "FAVOURITE GENRE", "TU GÉNERO FAVORITO") \
 X(IntroLang,     "LANGUAGE", "IDIOMA") \
 X(IntroEnter,    "ENTER THE LAB", "ENTRAR AL LAB") \
 X(IntroSave,     "SAVE", "GUARDAR") \
 X(IntroGranted,  "ACCESS GRANTED", "ACCESO CONCEDIDO") \
 X(IntroWelcome,  "WELCOME, {0}", "BIENVENIDO, {0}") \
 X(IntroDefault,  "Producer", "Productor") \
 X(TabMaster,     "MASTER", "MASTER") \
 X(TabPartFx,     "PART FX", "FX POR PARTE") \
 X(TabAdvanced,   "ADVANCED", "AVANZADO") \
 X(PfxTitle,      "PER-PART EFFECTS  (filter - EQ - punch - saturation - compressor - sends)", "EFECTOS POR PARTE  (filtro - EQ - punch - saturación - compresor - envíos)") \
 X(BtnAiPart,     "AI CHAIN: THIS PART", "CADENA IA: ESTA PARTE") \
 X(BtnAiAll,      "AI CHAIN: ALL PARTS", "CADENA IA: TODAS") \
 X(BtnResetPart,  "RESET PART", "REINICIAR PARTE") \
 X(BtnResetAll,   "RESET ALL", "REINICIAR TODO") \
 X(PfxHint,       "The AI listens to each sample and builds a chain for {0}. Press again for a new variation. Filter: left = low-pass, right = high-pass.", "La IA escucha cada sample y crea una cadena para {0}. Pulsa de nuevo para otra variación. Filtro: izquierda = pasa-bajos, derecha = pasa-altos.") \
 X(MsgChainPart,  "AI chain applied to {0} for {1}", "Cadena IA aplicada a {0} para {1}") \
 X(MsgChainAll,   "AI chains applied to all parts for {0}", "Cadenas IA aplicadas a todas las partes para {0}") \
 X(MsgFxReset,    "Effects reset", "Efectos reiniciados") \
 X(AdvHint,       "Detected plugins load only when you press LOAD: unloaded ones use no CPU or RAM.", "Los plugins detectados solo se cargan al pulsar CARGAR: los descargados no usan CPU ni RAM.") \
 X(AdvNotFound,   "not installed", "no instalado") \
 X(AdvScanning,   "searching...", "buscando...") \
 X(AdvFound,      "installed - ready to load", "instalado - listo para cargar") \
 X(AdvLoading,    "loading...", "cargando...") \
 X(AdvLoaded,     "active (runs after the master)", "activo (va después del master)") \
 X(AdvFailed,     "could not load", "no se pudo cargar") \
 X(BtnLoad,       "LOAD", "CARGAR") \
 X(BtnUnload,     "UNLOAD", "QUITAR") \
 X(BtnOpen,       "OPEN", "ABRIR") \
 X(BtnBypass,     "BYPASS", "BYPASS") \
 X(BtnRescan,     "RESCAN", "BUSCAR") \
 X(BtnAddFolder,  "ADD FOLDER", "AÑADIR CARPETA") \
 X(AdvDownload,   "Free download of the missing plugins", "Descarga gratis los que faltan") \
 X(MsgNoEditor,   "This plugin has no window", "Este plugin no tiene ventana") \
 X(ChooseVst,     "Choose a folder with VST3 plugins", "Elige una carpeta con plugins VST3")

enum class S
{
#define X(id, en, es) id,
    DL_STRINGS(X)
#undef X
    Count
};

inline juce::String tr (S id, int lang)
{
    static const char* t[][2] = {
#define X(id, en, es) { en, es },
        DL_STRINGS(X)
#undef X
    };
    return juce::String (juce::CharPointer_UTF8 (t[(int) id][lang != 0 ? 1 : 0]));
}

inline juce::String fmt (juce::String t, const juce::String& a = {}, const juce::String& b = {}, const juce::String& c = {})
{
    return t.replace ("{0}", a).replace ("{1}", b).replace ("{2}", c);
}
