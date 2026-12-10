#include "MoviePlayer.h"
#include "Scene.h"
#include "AssetManager.h"
#include "Camera.h"
#include "StringType.h"
#include "IntegerType.h"
#include "NumberType.h"
#include "GfxInternal.h"
#include "BuiltinType.h"
#include "File.h"
#include "ScriptThread.h"

#include <cctype>
#include <cstdio>
#include <cstring>

EntityType* tMoviePlayer;
String MoviePlayer::MovieName;
MoviePlayer* MoviePlayer::Instance;
bool MoviePlayer::MovieOpen = false;
BINKPTR MoviePlayer::BinkHandle = nullptr;
int MoviePlayer::StopPressedCommand = -1;
int MoviePlayer::PlayPressedCommand = -1;

namespace
{
    bool MoviePathHasPrefix(const char* path, const char* prefix)
    {
        while (*prefix)
        {
            if (!path || std::tolower(static_cast<unsigned char>(*path)) !=
                             std::tolower(static_cast<unsigned char>(*prefix)))
                return false;
            ++path;
            ++prefix;
        }
        return true;
    }

    //  Canonicalise an authored movie name to the "/data/...bik" form that
    //  FileBuffer resolves: the videos .naz entries are
    //  "data/cutsequences/cutsequence_final/<name>/<name>_pc_lores.bik",
    //  while the .main fragment property authors e.g.
    //  "/Cutsequences/cutsequence_final/sci_vignette/sci_vignette_pc_lores.bik"
    //  (or ".wmv", or bare "cutsequence_final/..."). The extension is always
    //  forced to ".bik", as SetMovie did before.
    void CanonicalMoviePath(char* outPath, std::size_t outSize, const char* movieName)
    {
        if (!outPath || outSize == 0)
            return;
        outPath[0] = '\0';
        if (!movieName || !*movieName)
            return;

        char work[1024] = {};
        std::size_t length = 0;
        for (const char* p = movieName; *p && length + 1 < sizeof(work); ++p)
            work[length++] = (*p == '\\') ? '/' : *p;

        char* slash = std::strrchr(work, '/');
        char* dot = slash ? std::strrchr(slash + 1, '.') : nullptr;
        if (dot)
            *dot = '\0';

        const char* tail = work;
        bool prependCutsequences = false;
        if (MoviePathHasPrefix(work, "/data_pc/"))
            tail = work + 9;
        else if (MoviePathHasPrefix(work, "/data/"))
            tail = work + 6;
        else if (MoviePathHasPrefix(work, "data_pc/"))
            tail = work + 8;
        else if (MoviePathHasPrefix(work, "data/"))
            tail = work + 5;
        else if (MoviePathHasPrefix(work, "cutsequence_final/"))
            prependCutsequences = true;
        else if (work[0] == '/')
            tail = work + 1;

        std::snprintf(outPath, outSize, "/data/%s%s.bik",
                      prependCutsequences ? "cutsequences/" : "", tail);
    }
}

String* MoviePlayer::GetResourceName(String* resname)
{
    *resname = GetMovie();
    return resname;
}

const char* MoviePlayer::GetMovie() const
{
    static String MovieName;

    MovieName = m_FrameInfo.m_MovieName;
    g_AssetManager->GetResourcePathSceneRelative(MovieName.m_Str);

    return MovieName.m_Str;
}

void MoviePlayer::SetMovie(const char* const moviename)
{
    if (!moviename || !*moviename)
    {
        m_FrameInfo.m_MovieName = moviename ? moviename : "";
        return;
    }

    //  The old chain fed the name through GetPlatformSpecificPath (which
    //  prepends "/data_pc" after stripping a "/data" prefix) and then through
    //  GetResourcePath again. GetResourcePath does not recognise "/data_pc/..."
    //  as already rooted (it checks "/data/" only, AssetManager.cpp
    //  GetResourcePath), so it prepended "/data" a second time:
    //  "/data/data_pc/Cutsequences/...". Even the single "/data_pc/..." form
    //  misses this port's archives, whose video entries are
    //  "data/cutsequences/..." - the form the bootstrap intro fallback
    //  (StartFirstMovieInScene) already uses successfully. Canonicalise the
    //  authored prefix directly instead; GetResourcePath still absolutises
    //  genuinely fragment-relative names via the loaded-asset stack.
    char normalized[1024] = {};
    std::size_t length = 0;
    for (const char* p = moviename; *p && length + 1 < sizeof(normalized); ++p)
        normalized[length++] = (*p == '\\') ? '/' : *p;

    const bool rooted = normalized[0] == '/' || MoviePathHasPrefix(normalized, "data/") ||
                        MoviePathHasPrefix(normalized, "data_pc/") ||
                        MoviePathHasPrefix(normalized, "cutsequence_final/");

    char canonical[1024] = {};
    if (!rooted && g_AssetManager)
    {
        String resolved;
        g_AssetManager->GetResourcePath(resolved, normalized);
        CanonicalMoviePath(canonical, sizeof(canonical), resolved.m_Str ? resolved.m_Str : normalized);
    }
    else
    {
        CanonicalMoviePath(canonical, sizeof(canonical), normalized);
    }

    //  Probing fallback for names that canonicalise outside cutsequences/:
    //  if the canonical path exists nowhere, try it under "/data/cutsequences/".
    if (canonical[0] && !MoviePathHasPrefix(canonical + 6, "cutsequences/") &&
        !FileBuffer::FindFileEverywhere(canonical, 0))
    {
        char alternative[1024] = {};
        std::snprintf(alternative, sizeof(alternative), "/data/cutsequences/%s", canonical + 6);
        m_FrameInfo.m_MovieName = FileBuffer::FindFileEverywhere(alternative, 0) ? alternative : canonical;
    }
    else
    {
        m_FrameInfo.m_MovieName = canonical;
    }
}

#ifdef PLATFORM_LINUX
void MoviePlayer::PlayNativeMovie(const char* dataPath)
{
    m_FrameInfo.m_MovieName = dataPath;
    Instance = this;
    m_StreamScriptId = -1;
    m_Flags.MovieClosed = true;
    m_FrameInfo.m_MovieStopped = true;
    m_FrameInfo.m_PlayingMovie = false;
    m_FrameInfo.PlayAllocated();
}

bool MoviePlayer::StartFirstMovieInScene(Node* root)
{
    (void)root;

    // The .main fragment loader does not link the scene tree yet, and
    // AssetManager::FindNodeById is still a stub, so walk the entity lists
    // directly to find the instantiated MoviePlayer objects.
    MoviePlayer* firstMovie = nullptr;
    MoviePlayer* introMovie = nullptr;

    for (unsigned int listIndex = 0; listIndex < 6; ++listIndex)
    {
        auto& entities = g_AssetManager->m_NodesList[listIndex];
        for (unsigned int i = 1; i < entities.size(); ++i)
        {
            Entity* entity = entities[i];
            if (!entity)
                continue;

            MoviePlayer* moviePlayer = dynamic_cast<MoviePlayer*>(entity);
            if (!moviePlayer)
                continue;

            const char* name = moviePlayer->m_FrameInfo.m_MovieName.m_Str;
            std::fprintf(stderr, "[MoviePlayer] candidate '%s'\n", name ? name : "");

            if (!firstMovie)
                firstMovie = moviePlayer;
            if (name && std::strstr(name, "intro_vignette") && !introMovie)
                introMovie = moviePlayer;
        }
    }

    MoviePlayer* moviePlayer = introMovie ? introMovie : firstMovie;
    if (!moviePlayer)
    {
        std::fprintf(stderr, "[MoviePlayer] no MoviePlayer found\n");
        return false;
    }

    const char* movieName = moviePlayer->m_FrameInfo.m_MovieName.m_Str;
    constexpr const char* defaultIntro =
        "/data/cutsequences/cutsequence_final/intro_vignette/intro_vignette_pc_lores.bik";
    if (!movieName || !*movieName || !FileBuffer::FindFileEverywhere(movieName, 0))
    {
        std::fprintf(stderr, "[MoviePlayer] candidate unavailable; using default intro path\n");
        movieName = defaultIntro;
    }

    std::fprintf(stderr, "[MoviePlayer] starting '%s'\n", movieName);

    //  Go through the script entry point (as the native Introcutscene
    //  flow does via playwithstopevent_allocated(1112)) so end-of-stream
    //  dispatches the stop-event script trigger (MoviePlayer::Update)
    //  instead of the bootstrap's direct PlayNativeMovie bypass, which
    //  never set m_StopEventScriptId and stranded the intro flow.
    moviePlayer->m_FrameInfo.m_MovieName = movieName;
    int stopEventId = 1112;
    moviePlayer->PlayWithStopEvent(&stopEventId);
    return true;
}
#endif

void MoviePlayer::SetRenderSubtitleNode(int* args)
{
    m_SubtitleNode = (Node*)args[0];
}

void MoviePlayer::DeallocateStream(int* args)
{
    m_FrameInfo.Stop();
    DeallocateStream_Impl();
}

void MoviePlayer::AllocateStream(int* args)
{
    if (args)
    {
        Instance = this;
        m_StreamScriptId = args[0];
        m_Flags.MovieClosed = true;
    }
    else
    {
        Instance = this;
        m_StreamScriptId = -1;
        m_Flags.MovieClosed = true;
    }
}

void MoviePlayer::PlayWithStopEventAllocated(int* args)
{
    m_StopEventScriptId = args[0];
    m_FrameInfo.PlayAllocated();
}

void MoviePlayer::PlayWithStopEvent(int* args)
{
    Instance = this;
    m_Flags.MovieClosed = true;
    m_StreamScriptId = -1;
    m_StopEventScriptId = args[0];

    m_FrameInfo.PlayAllocated();
}

void MoviePlayer::Stop(int* args)
{
    if (Scene::SceneInstance->m_PlayMode == Scene::MODE_STOP)
        TriggerGlobalScript(StopPressedCommand, nullptr);

    m_FrameInfo.Stop();
}

void MoviePlayer::PlayAllocated(int* args)
{
    m_FrameInfo.PlayAllocated();
}

const float MoviePlayer::GetVolume() const
{
    return m_Volume;
}

void MoviePlayer::SetVolume(const float volume)
{
    m_Volume = volume;
}

const float MoviePlayer::GetScaleX() const
{
    return m_ScaleX;
}

void MoviePlayer::SetScaleX(const float scalex)
{
    m_ScaleX = scalex;
}

const float MoviePlayer::GetScaleY() const
{
    return m_ScaleY;
}

void MoviePlayer::SetScaleY(const float scaley)
{
    m_ScaleY = scaley;
}

const short MoviePlayer::GetDisplacementX() const
{
    return m_DisplacementX;
}

void MoviePlayer::SetDisplacementX(const short dispx)
{
    m_DisplacementX = dispx;
}

const short MoviePlayer::GetDisplacementY() const
{
    return m_DisplacementY;
}

void MoviePlayer::SetDisplacementY(const short dispy)
{
    m_DisplacementY = dispy;
}

const float MoviePlayer::GetOpacity() const
{
    return m_Opacity;
}

void MoviePlayer::SetOpacity(const float opacity)
{
    m_Opacity = opacity;
}

void MoviePlayer::Play(int args)
{
    Instance = this;
    m_StreamScriptId = -1;
    m_Flags.MovieClosed = true;

    if (Scene::SceneInstance->m_PlayMode == Scene::PlayMode::MODE_STOP)
        TriggerGlobalScript(PlayPressedCommand, nullptr);

    m_FrameInfo.PlayAllocated();
}

MoviePlayer::~MoviePlayer()
{
    MESSAGE_CLASS_DESTROYED(MoviePlayer);

    if (Instance == this)
        DeallocateStream_Impl();

    delete m_FrameBuffer;
}

void MoviePlayer::Update()
{
    if (m_Flags.MovieClosed)
    {
        Scene::SceneInstance->FreeRewindBuffer();
        Scene::SceneInstance->ReleaseQuadTreeAndRenderlist();

        MovieOpen = true;
        m_FrameInfo.OpenMovie();
        m_Flags.MovieClosed = false;
    }

#ifndef PLATFORM_LINUX
    if (!m_Flags.HasFrameBuffer)
        delete m_FrameBuffer;
#else
    // The Linux bridge keeps the FrameBuffer registered on render layer 23
    // between frames, so it must outlive Update and is released by ~MoviePlayer
    // instead (deleting it here produced a use-after-free/double free).
#endif

    m_Flags.HasFrameBuffer = false;

    if (m_FrameInfo.m_PlayingMovie)
    {
        m_FrameInfo.m_ScaleX = m_ScaleX;
        m_FrameInfo.m_ScaleY = m_ScaleY;
        m_FrameInfo.m_DisplacementX = m_DisplacementX;
        m_FrameInfo.m_DisplacementY = m_DisplacementY;
        m_FrameInfo.m_Opacity = m_Opacity;
    }
    else
    {
        int stopeventid = m_StopEventScriptId;
        if (stopeventid >= 0)
        {
            m_StopEventScriptId = -1;
            TriggerGlobalScript(stopeventid, nullptr);

            //  The stop-event trigger itself resolves nowhere in
            //  native (no baked method 1112, no ScriptsList entry -
            //  verified against the binary); the cutscene advance
            //  comes from the scene VM script resuming the
            //  Introcutscene thread parked at its @722970 Case1 VMyield.
            //  Emulate that resume at end-of-stream: wake parked
            //  registry threads with a synthetic stack ref so the
            //  Introcutscene thread's popWait(6) at case 5/6 proceeds
            //  to CutsceneFinished. Registry-wide because the EOS may
            //  fire on a different MoviePlayer instance than the
            //  cutscene's own (whose fragment movie name may not open).
            ScriptThread::WakeAllYielded();
        }
    }

    if (m_FrameInfo._442A70())
    {
        const int streamscriptid = m_StreamScriptId;
        if (streamscriptid >= 0)
        {
            m_StreamScriptId = -1;
            TriggerGlobalScript(streamscriptid, nullptr);
        }
    }
}

void MoviePlayer::Render()
{
    if (m_FrameInfo.m_PlayingMovie)
    {
        if (!m_FrameBuffer)
            m_FrameBuffer = new FrameBuffer(50, 6, 2);

        m_FrameBuffer->Reset();
        m_Flags.HasFrameBuffer = 1;
        m_FrameInfo.ProcessFrame(m_FrameBuffer);
        m_FrameBuffer->_436BF0();
        m_FrameBuffer->_436040(23, 0);
    }

    if (m_SubtitleNode)
    {
        CameraMatrix* cammat = new CameraMatrix;
        cammat->m_Vec[0] = Camera::ActiveCameraPosition;
        cammat->m_Vec[1] = Scene::SceneInstance->m_ActiveCamera->m_CameraMatrix.m_Vec[0];
        cammat->m_Vec[2] = Scene::SceneInstance->m_ActiveCamera->m_CameraMatrix.m_Vec[1];
        cammat->m_Vec[3] = Scene::SceneInstance->m_ActiveCamera->m_CameraMatrix.m_Vec[2];
        cammat->m_Vec[4] = Scene::SceneInstance->m_ActiveCamera->m_CameraMatrix.m_Vec[3];
        cammat->m_Vec[5] = Scene::SceneInstance->m_ActiveCamera->m_CameraMatrix.m_Vec[4];

        m_SubtitleNode->_88C310(cammat);
        delete cammat;
    }
}

MoviePlayer* MoviePlayer::Create(AllocatorIndex)
{
    return new MoviePlayer;
}

void MoviePlayer::Register()
{
    tMoviePlayer = new EntityType("MoviePlayer");
    tMoviePlayer->InheritFrom(tNode);
    tMoviePlayer->SetCreator((CREATOR)Create);

    tMoviePlayer->RegisterProperty(tSTRING, "movie", (EntityGetterFunction)&GetMovie, (EntitySetterFunction)&SetMovie, "control=resource|type=*.*");
    tMoviePlayer->RegisterProperty(tNUMBER, "volume", (EntityGetterFunction)&GetVolume, (EntitySetterFunction)&SetVolume, "control=slider|min=0|max=1");
    tMoviePlayer->RegisterProperty(tNUMBER, "scaleX", (EntityGetterFunction)&GetScaleX, (EntitySetterFunction)&SetScaleX, "control=slider|min=0|max=1");
    tMoviePlayer->RegisterProperty(tNUMBER, "scaleY", (EntityGetterFunction)&GetScaleY, (EntitySetterFunction)&SetScaleY, "control=slider|min=0|max=1");
    tMoviePlayer->RegisterProperty(tINTEGER, "displacementX", (EntityGetterFunction)&GetDisplacementX, (EntitySetterFunction)&SetDisplacementX, "control=slider|min=-1024|max=1024");
    tMoviePlayer->RegisterProperty(tINTEGER, "displacementY", (EntityGetterFunction)&GetDisplacementY, (EntitySetterFunction)&SetDisplacementY, "control=slider|min=-1024|max=1024");
    tMoviePlayer->RegisterProperty(tNUMBER, "opacity", (EntityGetterFunction)&GetOpacity, (EntitySetterFunction)&SetOpacity, "control=slider|min=0|max=1");

    tMoviePlayer->RegisterScript("play", (EntityFunctionMember)&Play, 0, 0, 0, "control=button|text=play");
    tMoviePlayer->RegisterScript("play_allocated", (EntityFunctionMember)&PlayAllocated, 0, 0, 0, "control=button|text=play_allocated");
    tMoviePlayer->RegisterScript("stop", (EntityFunctionMember)&Stop, 0, 0, 0, "control=button|text=stop");
    tMoviePlayer->RegisterScript("playwithstopevent(integer)", (EntityFunctionMember)&PlayWithStopEvent);
    tMoviePlayer->RegisterScript("playwithstopevent_allocated(integer)", (EntityFunctionMember)&PlayWithStopEventAllocated);
    tMoviePlayer->RegisterScript("allocate_stream(integer)", (EntityFunctionMember)&AllocateStream, 0, 0, 0, "control=button|text=allocate_stream");
    tMoviePlayer->RegisterScript("deallocate_stream", (EntityFunctionMember)&DeallocateStream);
    tMoviePlayer->RegisterScript("setrendersubtitlenode(entity)", (EntityFunctionMember)&SetRenderSubtitleNode);

    tMoviePlayer->PropagateProperties();

    StopPressedCommand = GetCommand("stop_pressed", true);
    PlayPressedCommand = GetCommand("play_pressed", true); //  native @88B723 push $0x9CD1F4 "play_pressed", call GetCommand @872590 (port previously had the invented "play_command", absent from the binary)
}

MoviePlayer::FrameInfo::FrameInfo()
{
    MESSAGE_CLASS_CREATED(FrameInfo);

    m_MovieStopped = true;
    m_ScaleX = 1;
    m_ScaleY = 1;
    m_DisplacementX = 0;
    m_DisplacementY = 0;
    m_Opacity = 1;
    m_PlayingMovie = false;
    m_FrameTexture = nullptr;
    m_MovieFile = nullptr;
}

MoviePlayer::FrameInfo::~FrameInfo()
{
    MESSAGE_CLASS_DESTROYED(FrameInfo);

    Stop();

    if (BinkHandle)
    {
        BinkWrapper::BinkClose(BinkHandle);
        BinkHandle = NULL;
    }
}

void MoviePlayer::FrameInfo::Stop()
{
    if (!m_MovieStopped)
    {
        m_MovieStopped = true;
        m_PlayingMovie = false;
    }

#ifdef PLATFORM_LINUX
    if (m_FrameTexture && m_FrameTexture->m_Texture)
    {
        BinkWrapper::BinkDestroyTexture(m_FrameTexture->m_Texture);
        m_FrameTexture->m_Texture = nullptr;
    }
    if (BinkHandle)
    {
        BinkWrapper::BinkClose(BinkHandle);
        BinkHandle = nullptr;
    }
#endif

    delete m_FrameTexture;
    delete m_MovieFile;
    m_FrameTexture = nullptr;
    m_MovieFile = nullptr;
}

void MoviePlayer::FrameInfo::ProcessFrame(FrameBuffer* fb)
{
    if (m_MovieStopped || !m_PlayingMovie)
        return;

#ifdef PLATFORM_LINUX
    // Native path: decode through FFmpeg and upload into a Texture_OGL stored
    // in Texture::m_Texture. Mirrors the binary's ProcessFrame @0x442a90:
    // black background quad, alpha channel off, then the textured quad.
    BinkWrapper::BinkDoFrame(BinkHandle);
    if (!BinkWrapper::BinkUpdateTexture(BinkHandle, &m_FrameTexture->m_Texture))
        return;

    static bool loggedFirstFrame = false;
    if (!loggedFirstFrame)
    {
        loggedFirstFrame = true;
        std::fprintf(stderr, "[MoviePlayer] first frame uploaded (%dx%d)\n",
                     BinkHandle->Width, BinkHandle->Height);
    }

    if (BinkHandle->FrameNum == BinkHandle->Frames)
    {
        if (m_PlayingMovie)
            std::fprintf(stderr, "[MoviePlayer] end of stream at frame %u\n",
                         BinkHandle->FrameNum);
        m_PlayingMovie = false;
    }
    else
    {
        BinkWrapper::BinkNextFrame(BinkHandle);
        m_PlayingMovie = true;
    }

    while (BinkWrapper::BinkWait(BinkHandle));

    const ScreenResolution& screenRes = g_GfxInternal->GetViewportResolution();
    m_AspectRatioX = (float)screenRes.x / (float)BinkHandle->Width;
    m_AspectRatioY = (float)screenRes.y / (float)BinkHandle->Height;
    field_30 = (float)screenRes.x;
    field_34 = (float)screenRes.y;
    field_38 = m_AspectRatioX * m_ScaleX;
    field_3C = m_AspectRatioY * m_ScaleY;

    if (!fb)
        return;

    const float x0 = (float)m_DisplacementX;
    const float y0 = (float)m_DisplacementY;
    const float x1 = x0 + (float)BinkHandle->Width * field_38;
    const float y1 = y0 + (float)BinkHandle->Height * field_3C;

    const Vector2f topLeft(x0, y0);
    const Vector2f bottomLeft(x0, y1);
    const Vector2f topRight(x1, y0);
    const Vector2f bottomRight(x1, y1);

    fb->SubmitRenderQuad2D_Command({ 0.f, 0.f },
                                   { 0.f, (float)screenRes.y },
                                   { (float)screenRes.x, 0.f },
                                   { (float)screenRes.x, (float)screenRes.y },
                                   ColorRGB(0.f, 0.f, 0.f, 1.f));
    fb->SubmitEnableAlphaChannelCommand(false);
    fb->SubmitRenderTexturedQuad2D_3Command(m_FrameTexture,
                                            topLeft, bottomLeft, topRight, bottomRight,
                                            Vector2f(0.f, 0.f), Vector2f(0.f, 1.f),
                                            Vector2f(1.f, 0.f), Vector2f(1.f, 1.f),
                                            ColorRGB(1.f, 1.f, 1.f, m_Opacity));
    return;
#else

    BinkWrapper::BinkDoFrame(BinkHandle);
    LPDIRECT3DTEXTURE9 frameTexture = m_FrameTexture->GetDirect3DTexture();
    D3DLOCKED_RECT lockedRect;

    if (FAILED(frameTexture->LockRect(NULL, &lockedRect, nullptr, NULL)))
        return;

    BinkWrapper::BinkCopyToBuffer(BinkHandle, lockedRect.pBits, lockedRect.Pitch, BinkHandle->Height, 0, 0, 0x80000003);    //  NOTE: BINKSURFACE32BGRX.

    LPDIRECT3DTEXTURE9 frameTextureLocked = m_FrameTexture->GetDirect3DTexture();
    frameTextureLocked->UnlockRect(0);

    if (BinkHandle->FrameNum == BinkHandle->Frames)
    {
        m_PlayingMovie = false;
    }
    else
    {
        BinkWrapper::BinkNextFrame(BinkHandle);
        m_PlayingMovie = true;
    }

    while (BinkWrapper::BinkWait(BinkHandle));

    const ScreenResolution& screenRes = g_GfxInternal->GetViewportResolution(); //  NOTE: original code calls this 5 times in multiple lines. Redundant and replaced with single call here.
    m_AspectRatioX = (float)screenRes.x / (float)BinkHandle->Width;
    m_AspectRatioY = (float)screenRes.y / (float)BinkHandle->Height;
    field_38 = m_AspectRatioX * m_ScaleX;
    field_3C = m_AspectRatioY * m_ScaleY;

    //const Vector2f topLeft(0.f, 0.f);
    //const Vector2f bottomLeft(0.f, screenRes.y);
    //const Vector2f topRight(screenRes.y, screenRes.x);
    //const Vector2f bottomRight((float)BinkHandle->Width, );

    //fb->SubmitRenderQuad2D_Command(topLeft, bottomLeft, topRight, bottomRight, BuiltinType::ColorBlack);
#endif
}

void MoviePlayer::FrameInfo::OpenMovie()
{
    m_MovieFile = new FileBuffer(m_MovieName.m_Str, 0x21, true);

#ifdef PLATFORM_LINUX
    // .naz entries have no OS file handle, so BinkOpen takes the FileBuffer
    // and reads through it (FFmpeg AVIO). Loose files work the same way.
    if (!m_MovieFile->IsFileOpen())
    {
        debug("OpenMovie: failed to open '%s'!\n", m_MovieName.m_Str);
        return;
    }

    BinkHandle = BinkWrapper::BinkOpen(m_MovieFile, 0xA00000);
    if (!BinkHandle)
    {
        std::fprintf(stderr, "[MoviePlayer] BinkOpen('%s') failed\n", m_MovieName.m_Str);
        BinkWrapper::BinkGetError();
        return;
    }
    std::fprintf(stderr, "[MoviePlayer] opened '%s' (%ux%u @ %u fps)\n",
                 m_MovieName.m_Str, BinkHandle->Width, BinkHandle->Height,
                 BinkHandle->FrameRate);
#else
    HANDLE filehnd = m_MovieFile->GetFileHandle();

    if (filehnd)
    {
        BinkHandle = BinkWrapper::BinkOpen(filehnd, 0xA00000);
        if (!BinkHandle)
            BinkWrapper::BinkGetError();
    }
    //  NOTE: lolwhat, just casually ignoring fileHandle being NULL.
#ifdef INCLUDE_FIXES
    else
    {
        debug("OpenMovie: MovieFile handle is NULL!");
        return;
    }
#endif
#endif

    m_FrameTexture = new Texture({ *(unsigned int*)BinkHandle, *(unsigned int*)((int)BinkHandle + 4) }, 1, 4);
}

bool MoviePlayer::FrameInfo::_442A70() const
{
    return true;
}

void MoviePlayer::FrameInfo::PlayAllocated()
{
    if (m_MovieStopped)
    {
        m_PlayingMovie = true;
        m_MovieStopped = 0;
    }
}
