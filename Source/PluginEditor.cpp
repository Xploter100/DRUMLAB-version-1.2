#include "PluginEditor.h"

using namespace juce;
using namespace dl;

static const char* kExt = "*.wav;*.mp3;*.aif;*.aiff;*.flac;*.ogg";
// posicion y tamano relativo de cada parte en la bateria
static const float kPx[8] { 0.50f, 0.28f, 0.14f, 0.10f, 0.24f, 0.52f, 0.80f, 0.84f };
static const float kPy[8] { 0.64f, 0.54f, 0.80f, 0.36f, 0.18f, 0.28f, 0.24f, 0.68f };
static const float kPr[8] { 0.20f, 0.13f, 0.09f, 0.10f, 0.10f, 0.12f, 0.16f, 0.10f };

//==============================================================================
DrumlabContent::DrumlabContent (DrumlabAudioProcessor& p, Profile& pr, std::function<void(float)> sc)
    : proc (p), profile (pr), onScale (std::move (sc))
{
    setLookAndFeel (&laf);
    proc.brain.start();                    // carga o entrena la red (segundo plano)

    auto add = [this] (Component& c) { addAndMakeVisible (c); };

    kitBtn.setButtonText (T (S::BtnKit));
    kitBtn.onClick = [this]
    {
        proc.defaultKit (genreIndex());
        message = fmt (T (S::MsgKitSynth), genreName (genreIndex()));
    };
    clearBtn.setButtonText (T (S::BtnClear));
    clearBtn.onClick = [this] { proc.clearKit(); message = T (S::MsgKitCleared); };
    exportBtn.setButtonText (T (S::BtnExport));
    exportBtn.onClick = [this] { showExportMenu(); };
    seqBtn.setButtonText ("SEQ");
    seqBtn.setClickingTogglesState (true);
    genBtn.setButtonText (T (S::BtnGen));
    genBtn.onClick = [this] { generate(); };
    autoBtn.setButtonText (T (S::BtnAuto));
    autoBtn.onClick = [this] { proc.autoMaster(); message = T (S::MsgAnalysing); };
    sendBtn.setButtonText (T (S::BtnSend));
    sendBtn.onClick = [this] { sendChat(); };
    for (auto* b : { &kitBtn, &clearBtn, &exportBtn, &seqBtn, &genBtn, &autoBtn, &sendBtn }) add (*b);

    for (int g = 0; g < kGenres; ++g) genreBox.addItem (genreName (g), g + 1);
    add (genreBox);
    genreAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "genre", genreBox);
    seqAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "seq", seqBtn);

    creativity.setSliderStyle (Slider::LinearHorizontal);
    creativity.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    add (creativity);
    crAtt = std::make_unique<SliderAtt> (proc.apvts, "creativity", creativity);

    for (int i = 0; i < 3; ++i)
    {
        const size_t k = (size_t) i;
        playBtn[k].setButtonText (T (S::BtnPlay));
        useBtn[k].setButtonText (T (S::BtnUse));
        nopeBtn[k].setButtonText (T (S::BtnNope));
        playBtn[k].setClickingTogglesState (false);
        playBtn[k].onClick = [this, i] { proc.auditionOpt = (proc.auditionOpt.load() == i) ? -1 : i; };
        useBtn[k].onClick  = [this, i] { useOption (i); };
        nopeBtn[k].onClick = [this, i] { rejectOption (i); };
        for (auto* b : { &playBtn[k], &useBtn[k], &nopeBtn[k] }) { b->setEnabled (false); add (*b); }
    }

    for (int i = 0; i < kMasterN; ++i)
    {
        auto& s = mSliders[(size_t) i];
        s.setSliderStyle (Slider::LinearHorizontal);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        add (s);
        mAtts[(size_t) i] = std::make_unique<SliderAtt> (proc.apvts, masterId (i), s);
    }

    chatInput.setFont (Font (FontOptions (13.f)));
    chatInput.setTextToShowWhenEmpty (T (S::ChatHint), pal::cream.withAlpha (0.45f));
    chatInput.onReturnKey = [this] { sendChat(); };
    add (chatInput);

    dragPad.onDragStart = [this]
    {
        if (dragFiles.isEmpty()) return;
        StringArray s;
        for (auto& f : dragFiles) s.add (f.getFullPathName());
        DragAndDropContainer::performExternalDragDropOfFiles (s, false, &dragPad);
    };
    addChildComponent (dragPad);

    // pestanas del panel inferior derecho: MASTER / EFECTOS POR PARTE / AVANZADO
    for (int i = 0; i < 3; ++i)
    {
        tabBtn[(size_t) i].setClickingTogglesState (false);
        tabBtn[(size_t) i].onClick = [this, i] { setTab (i); };
        add (tabBtn[(size_t) i]);
    }
    for (int i = 0; i < kPartFxN; ++i)
    {
        auto& s = fxSliders[(size_t) i];
        s.setSliderStyle (Slider::LinearHorizontal);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        add (s);
    }
    selectFxPart (0);
    aiPartBtn.onClick = [this] { aiChain (false); };
    aiAllBtn.onClick = [this] { aiChain (true); };
    resetPartBtn.onClick = [this] { for (int i = 0; i < kPartFxN; ++i) setParam (partFxId (selFxPart, i), 0.f); message = T (S::MsgFxReset); };
    resetAllBtn.onClick = [this] { for (int p = 0; p < kParts; ++p) for (int i = 0; i < kPartFxN; ++i) setParam (partFxId (p, i), 0.f); message = T (S::MsgFxReset); };
    rescanBtn.onClick = [this] { proc.rack.rescan(); };
    addFolderBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> (T (S::ChooseVst), File());
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this] (const FileChooser& fc)
        {
            const auto d = fc.getResult();
            if (! d.isDirectory()) return;
            profile.extraFolders.addIfNotAlreadyThere (d.getFullPathName());
            profile.save();
            proc.rack.setExtraFolders (profile.extraFolders);
            proc.rack.rescan();
        });
    };
    for (auto* b : { &aiPartBtn, &aiAllBtn, &resetPartBtn, &resetAllBtn, &rescanBtn, &addFolderBtn }) add (*b);
    for (int i = 0; i < FxRack::kSlots; ++i)
    {
        const size_t k = (size_t) i;
        loadBtn[k].onClick = [this, i]
        {
            const auto status = proc.rack.getStatus (i);
            if (status == FxRack::Loaded) { rackWin[(size_t) i].reset(); proc.rack.unload (i); }
            else if (status == FxRack::Found || status == FxRack::Failed) proc.rack.load (i);
        };
        openBtn[k].onClick = [this, i] { openRackWindow (i); };
        bypBtn[k].setClickingTogglesState (true);
        bypAtts[k] = std::make_unique<ButtonAtt> (proc.apvts, "fxbyp" + String (i), bypBtn[k]);
        for (auto* b : { &loadBtn[k], &openBtn[k], &bypBtn[k] }) add (*b);
    }
    downloadLink.setURL (URL ("https://sites.google.com/view/tapelab-free-vst3-audio-plugin/full-page-embed"));
    downloadLink.setFont (Font (FontOptions (12.f)).boldened(), false, Justification::centredLeft);
    downloadLink.setColour (HyperlinkButton::textColourId, pal::ochre);
    add (downloadLink);
    refreshTexts();
    setTab (0);

    if (profile.done) addMessage (false, fmt (T (S::Greeting), profile.name));

    setSize (1120, 700);
    startTimerHz (30);
    if (! profile.done) startIntro (true);
}

DrumlabContent::~DrumlabContent()
{
    stopTimer();
    for (auto& w : rackWin) w.reset();     // las ventanas de los plugins alojados se cierran primero
    setLookAndFeel (nullptr);
}

int DrumlabContent::genreIndex() const { return jlimit (0, kGenres - 1, genreBox.getSelectedId() - 1); }

void DrumlabContent::setParam (const String& id, float v)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

//==============================================================================
void DrumlabContent::resized()
{
    const int W = getWidth();
    titleRect = { 244, 8, 200, 46 };
    if (intro != nullptr) intro->setBounds (getLocalBounds());
    kitBtn.setBounds (24, 22, 120, 28);
    clearBtn.setBounds (150, 22, 80, 28);
    exportBtn.setBounds (W - 24 - 110, 22, 110, 28);
    seqBtn.setBounds (W - 24 - 110 - 8 - 90, 22, 90, 28);
    dragPad.setBounds (W - 24 - 110 - 8 - 90 - 8 - 120, 22, 120, 28);

    kitArea = { 24, 84, 496, 310 };
    gridArea = { 24, 408, 496, 268 };
    aiPanel = { 536, 84, 560, 250 };
    masterPanel = { 536, 346, 560, 330 };

    for (int i = 0; i < 8; ++i)
        chips[(size_t) i] = { kitArea.getX() + 10 + (int) (59.5f * (float) i), kitArea.getBottom() - 36, 56, 26 };

    genreBox.setBounds (556, 112, 170, 26);
    genBtn.setBounds (734, 112, 130, 26);
    creativity.setBounds (880, 112, 190, 26);
    for (int i = 0; i < 3; ++i)
    {
        const int x = 556 + i * 177, y = 164;
        cards[(size_t) i] = { x, y, 165, 160 };
        playBtn[(size_t) i].setBounds (x + 8, y + 160 - 32, 46, 24);
        useBtn[(size_t) i].setBounds (x + 58, y + 160 - 32, 46, 24);
        nopeBtn[(size_t) i].setBounds (x + 108, y + 160 - 32, 48, 24);
    }

    tabBtn[0].setBounds (556, 350, 84, 22);
    tabBtn[1].setBounds (644, 350, 120, 22);
    tabBtn[2].setBounds (768, 350, 100, 22);
    for (int i = 0; i < 8; ++i) fxChips[(size_t) i] = { 556 + i * 64, 382, 60, 24 };
    for (int i = 0; i < kPartFxN; ++i) fxSliders[(size_t) i].setBounds (556 + 54, 416 + i * 21, 190, 20);
    aiPartBtn.setBounds (836, 416, 240, 28);
    aiAllBtn.setBounds (836, 450, 240, 28);
    resetPartBtn.setBounds (836, 490, 116, 26);
    resetAllBtn.setBounds (960, 490, 116, 26);
    for (int i = 0; i < FxRack::kSlots; ++i)
    {
        const int y = 380 + i * 58 + 13;
        loadBtn[(size_t) i].setBounds (836, y, 80, 26);
        openBtn[(size_t) i].setBounds (922, y, 64, 26);
        bypBtn[(size_t) i].setBounds (992, y, 74, 26);
    }
    rescanBtn.setBounds (556, 616, 100, 26);
    addFolderBtn.setBounds (662, 616, 150, 26);
    downloadLink.setBounds (826, 616, 250, 26);

    autoBtn.setBounds (556, 372, 250, 26);
    for (int i = 0; i < kMasterN; ++i) mSliders[(size_t) i].setBounds (556 + 54, 404 + i * 21, 150, 20);
    chatArea = { 822, 372, 258, 224 };
    chatInput.setBounds (822, 604, 196, 26);
    sendBtn.setBounds (1022, 604, 58, 26);
}

//==============================================================================
// Acciones
void DrumlabContent::generate()
{
    if (! proc.brain.isReady())
    {
        message = fmt (T (S::Learning), String ((int) (proc.brain.progress() * 100.f)));
        return;
    }
    bool present[kParts];
    bool any = false;
    for (int p = 0; p < kParts; ++p) { present[p] = proc.bank.has (p); any = any || present[p]; }
    if (! any) { message = T (S::MsgNeedSamples); return; }

    proc.auditionOpt = -1;
    for (int i = 0; i < 3; ++i)
    {
        Pattern pat;
        if (proc.brain.generate (genreIndex(), i, (float) creativity.getValue() * 0.01f, present, pat))
        {
            opts[(size_t) i].pat = pat;
            opts[(size_t) i].valid = true;
            proc.setPattern (1 + i, pat);
        }
    }
    usedOpt = -1;
    message = T (S::MsgOptions);
}

void DrumlabContent::useOption (int i)
{
    auto& o = opts[(size_t) i];
    if (! o.valid) return;
    proc.setPattern (0, o.pat);
    setParam ("swing", o.pat.swing * 100.f);
    proc.brain.feedback (genreIndex(), i, o.pat, true);
    usedOpt = i;
    message = fmt (T (S::MsgUsed), String ("ABC").substring (i, i + 1), String (proc.brain.numFeedback()));
    if (! chatUsed) proc.autoMaster();
}

void DrumlabContent::rejectOption (int i)
{
    auto& o = opts[(size_t) i];
    if (! o.valid) return;
    proc.brain.feedback (genreIndex(), i, o.pat, false);
    bool present[kParts];
    for (int p = 0; p < kParts; ++p) present[p] = proc.bank.has (p);
    Pattern np;
    if (proc.brain.generate (genreIndex(), i, (float) creativity.getValue() * 0.01f, present, np))
    {
        o.pat = np;
        proc.setPattern (1 + i, np);
    }
    if (usedOpt == i) usedOpt = -1;
    message = T (S::MsgNope);
}

void DrumlabContent::addMessage (bool user, const String& text)
{
    Msg m;
    m.user = user;
    m.text = text;
    AttributedString a;
    a.setWordWrap (AttributedString::byWord);
    a.append (text, Font (FontOptions (13.f)), pal::cream);
    m.lay.createLayout (a, 214.f);
    m.h = m.lay.getHeight() + 16.f;
    msgs.push_back (std::move (m));
    if (msgs.size() > 40) msgs.erase (msgs.begin());
}

void DrumlabContent::sendChat()
{
    const auto t = chatInput.getText().trim();
    if (t.isEmpty() || thinking || morphing) return;
    chatInput.clear();
    addMessage (true, t);
    pendingChat = chatInterpret (t, proc.readMaster(), profile.lang == 1);
    chatUsed = true;
    thinking = true;
    thinkEnd = Time::getMillisecondCounter() + jmin (2600u, 1200u + 25u * (juce::uint32) t.length());
}

void DrumlabContent::assignDropped (const File& f, int targetPart)
{
    const int p = targetPart >= 0 ? targetPart : detectPart (f);
    if (p >= 0)
    {
        proc.assignFile (p, f);
        message = fmt (T (S::MsgAssigned), partName (p), f.getFileName());
        return;
    }
    PopupMenu m;
    m.addSectionHeader (fmt (T (S::WhichPart), f.getFileName()));
    for (int i = 0; i < kParts; ++i) m.addItem (i + 1, partName (i));
    m.showMenuAsync (PopupMenu::Options(), [this, f] (int r) { if (r > 0) proc.assignFile (r - 1, f); });
}

void DrumlabContent::filesDropped (const StringArray& files, int x, int y)
{
    const Point<int> pt (x, y);
    int target = -1;
    for (int p = 0; p < kParts; ++p)
        if (chips[(size_t) p].contains (pt)) target = p;
    if (target < 0 && kitArea.contains (pt))
        for (int p = 0; p < kParts; ++p)
            if (proc.bank.has (p) && partRect (p).contains (pt.toFloat())) target = p;

    bool done[kParts] {};
    int count = 0;
    for (auto& path : files)
    {
        const File f (path);
        if (f.isDirectory())
        {
            Array<File> found;
            f.findChildFiles (found, File::findFiles, true, kExt);
            std::sort (found.begin(), found.end(), [] (const File& a, const File& b) { return a.getFullPathName() < b.getFullPathName(); });
            for (auto& file : found)
            {
                const int p = detectPart (file);
                if (p >= 0 && ! done[p]) { proc.assignFile (p, file); done[p] = true; ++count; }
            }
        }
        else if (f.existsAsFile()) { assignDropped (f, target); ++count; }
    }
    if (files.size() > 0 && count > 1) message = fmt (T (S::MsgDropped), String (count));
    else if (count == 0) message = T (S::MsgNoAudio);
}

//==============================================================================
// Exportacion
int DrumlabContent::exportBars() const
{
    return jlimit (1, 16, (int) proc.apvts.state.getProperty ("exportBars", 4));
}

String DrumlabContent::baseName() const
{
    return "DRUMLAB_" + String (genreName (genreIndex())).removeCharacters (" &-") + "_" + String ((int) std::round (proc.getBpm())) + "bpm";
}

void DrumlabContent::startExportTo (const File& target, bool stems, bool forDrag)
{
    bool any = false;
    for (int p = 0; p < kParts; ++p) any = any || proc.bank.has (p);
    if (! any) { message = T (S::MsgNothing); return; }
    if (proc.getExportStatus() == 1) { message = T (S::MsgStill); return; }
    exportForDrag = forDrag;
    dragFiles.clear();
    dragPad.setVisible (false);
    message = fmt (T (S::MsgRendering), String (exportBars()) + " " + T (exportBars() == 1 ? S::Bar : S::Bars), stems ? T (S::AsStems) : String());
    DrumlabAudioProcessor::ExportRequest rq;
    rq.bars = exportBars(); rq.stems = stems; rq.target = target; rq.baseName = baseName();
    proc.startExport (rq);
}

void DrumlabContent::showExportMenu()
{
    PopupMenu m, bars;
    const int cur = exportBars();
    for (int b : { 1, 2, 4, 8, 16 }) bars.addItem (100 + b, String (b) + " " + T (b == 1 ? S::Bar : S::Bars), true, b == cur);
    m.addSubMenu (T (S::MenuLength), bars);
    m.addSeparator();
    m.addItem (1, T (S::MenuFull));
    m.addItem (2, T (S::MenuStems));
    m.addSeparator();
    m.addItem (3, T (S::MenuSendFull));
    m.addItem (4, T (S::MenuSendStems));

    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&exportBtn), [this] (int r)
    {
        const auto docs = File::getSpecialLocation (File::userDocumentsDirectory);
        if (r >= 101 && r <= 116) { proc.apvts.state.setProperty ("exportBars", r - 100, nullptr); message = fmt (T (S::MsgLen), String (r - 100)); }
        else if (r == 1)
        {
            chooser = std::make_unique<FileChooser> (T (S::SaveFull), docs.getChildFile (baseName() + ".wav"), "*.wav");
            chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                                  [this] (const FileChooser& fc) { const auto f = fc.getResult(); if (f != File()) startExportTo (f.withFileExtension ("wav"), false, false); });
        }
        else if (r == 2)
        {
            chooser = std::make_unique<FileChooser> (T (S::ChooseFolder), docs);
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                                  [this] (const FileChooser& fc) { const auto f = fc.getResult(); if (f != File()) startExportTo (f.getChildFile (baseName()), true, false); });
        }
        else if (r == 3) startExportTo (docs.getChildFile ("DRUMLAB Exports").getChildFile (baseName() + ".wav"), false, true);
        else if (r == 4) startExportTo (docs.getChildFile ("DRUMLAB Exports").getChildFile (baseName()), true, true);
    });
}

//==============================================================================
void DrumlabContent::timerCallback()
{
    timeSec += 1.f / 30.f;
    const auto now = Time::getMillisecondCounter();

    for (int p = 0; p < kParts; ++p)
    {
        const float target = proc.bank.has (p) ? 1.f : 0.f;
        float& a = appear[(size_t) p];
        a = jlimit (0.f, 1.f, a + (target > a ? 0.06f : -0.09f));
        const float h = proc.engine.hit[(size_t) p].load();
        hitA[(size_t) p] = h;
        proc.engine.hit[(size_t) p].store (h * 0.85f);
    }

    if (thinking && now >= thinkEnd)
    {
        thinking = false;
        addMessage (false, pendingChat.reply);
        if (pendingChat.wantsReset) proc.autoMaster();
        else if (pendingChat.understood)
        {
            morphFrom = proc.readMaster();
            morphTo = pendingChat.target;
            morphStart = now;
            morphing = true;
        }
    }
    if (morphing)       // los ajustes se mueven poco a poco para poder escucharlos
    {
        const float t = jmin (1.f, (float) (now - morphStart) / 2000.f);
        const float e = t * t * (3.f - 2.f * t);
        for (int i = 0; i < kMasterN; ++i)
            setParam (masterId (i), (morphFrom.v[i] + (morphTo.v[i] - morphFrom.v[i]) * e) * masterScale (i));
        if (t >= 1.f) morphing = false;
    }

    const int ser = proc.getExportSerial();
    if (ser != lastExportSerial)
    {
        lastExportSerial = ser;
        message = proc.getExportMessage();
        if (proc.getExportStatus() == 2 && exportForDrag)
        {
            dragFiles = proc.getExportFiles();
            dragPad.setVisible (true);
            message += T (S::MsgDrag);
        }
    }
    if (proc.getMasterRevision() != lastMasterRev)
    {
        lastMasterRev = proc.getMasterRevision();
        message = fmt (T (S::MsgMaster), genreName (genreIndex()));
        addMessage (false, "I analysed your pattern and set an automatic master for " + String (genreName (genreIndex()))
                           + ". If you want it different, just tell me.");
    }

    bool anyMissing = false;
    for (int i = 0; i < FxRack::kSlots; ++i)
    {
        const size_t k = (size_t) i;
        const auto status = proc.rack.getStatus (i);
        const bool loaded = status == FxRack::Loaded;
        if (! loaded && rackWin[k] != nullptr) rackWin[k].reset();      // el plugin ya no esta cargado
        anyMissing = anyMissing || status == FxRack::NotFound;
        const auto txt = T (loaded ? S::BtnUnload : S::BtnLoad);
        if (loadBtn[k].getButtonText() != txt) loadBtn[k].setButtonText (txt);
        loadBtn[k].setEnabled (loaded || status == FxRack::Found || status == FxRack::Failed);
        openBtn[k].setEnabled (loaded);
        bypBtn[k].setEnabled (loaded);
    }
    rescanBtn.setEnabled (! proc.rack.isScanning());
    downloadLink.setVisible (tab == tabAdvanced && anyMissing);

    const bool ready = proc.brain.isReady();
    genBtn.setEnabled (ready);
    for (int i = 0; i < 3; ++i)
    {
        const bool v = opts[(size_t) i].valid;
        playBtn[(size_t) i].setEnabled (v);
        useBtn[(size_t) i].setEnabled (v);
        nopeBtn[(size_t) i].setEnabled (v);
        playBtn[(size_t) i].setToggleState (proc.auditionOpt.load() == i, dontSendNotification);
        useBtn[(size_t) i].setToggleState (usedOpt == i, dontSendNotification);
    }
    repaint();
}

//==============================================================================
// Mouse
Rectangle<float> DrumlabContent::partRect (int p) const
{
    const auto reg = kitArea.withTrimmedBottom (44).reduced (10).toFloat();
    const float r = kPr[p] * reg.getHeight();
    return Rectangle<float> (reg.getX() + kPx[p] * reg.getWidth() - r, reg.getY() + kPy[p] * reg.getHeight() - r, 2.f * r, 2.f * r);
}

void DrumlabContent::mouseMove (const MouseEvent& e)
{
    const auto pt = e.getPosition();
    hoverChip = -1; hoverPart = -1;
    for (int p = 0; p < kParts; ++p) if (chips[(size_t) p].contains (pt)) hoverChip = p;
    for (int p = 0; p < kParts; ++p)
        if (proc.bank.has (p) && partRect (p).getCentre().getDistanceFrom (pt.toFloat()) <= partRect (p).getWidth() * 0.5f) hoverPart = p;
}

void DrumlabContent::mouseDown (const MouseEvent& e)
{
    const auto pt = e.getPosition();
    if (titleRect.contains (pt)) { showSizeMenu(); return; }
    if (tab == tabPartFx)
        for (int p = 0; p < kParts; ++p)
            if (fxChips[(size_t) p].contains (pt)) { selectFxPart (p); return; }
    for (int p = 0; p < kParts; ++p)
        if (chips[(size_t) p].contains (pt))
        {
            if (e.mods.isPopupMenu()) { proc.clearPart (p); message = fmt (T (S::MsgRemoved), partName (p)); return; }
            chooser = std::make_unique<FileChooser> (fmt (T (S::SelectSample), partName (p)), File(), kExt);
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                                  [this, p] (const FileChooser& fc) { const auto f = fc.getResult(); if (f.existsAsFile()) assignDropped (f, p); });
            return;
        }

    if (kitArea.contains (pt))
        for (int p = 0; p < kParts; ++p)
            if (proc.bank.has (p) && partRect (p).getCentre().getDistanceFrom (pt.toFloat()) <= partRect (p).getWidth() * 0.5f)
            {
                if (e.mods.isPopupMenu()) { proc.clearPart (p); message = fmt (T (S::MsgRemoved), partName (p)); }
                else proc.triggerFromUI (p, 0.85f);
                return;
            }

    if (gridArea.contains (pt))        // editar el patron a mano: clic activa / desactiva un golpe
    {
        std::vector<int> rows;
        for (int p = 0; p < kParts; ++p) if (proc.bank.has (p)) rows.push_back (p);
        if (rows.empty()) return;
        const float x0 = (float) gridArea.getX() + 64.f, cw = ((float) gridArea.getWidth() - 76.f) / (float) kSteps;
        const float y0 = (float) gridArea.getY() + 40.f, rh = jmin (24.f, ((float) gridArea.getHeight() - 52.f) / (float) rows.size());
        const int col = (int) std::floor (((float) pt.x - x0) / cw), row = (int) std::floor (((float) pt.y - y0) / rh);
        if (col >= 0 && col < kSteps && row >= 0 && row < (int) rows.size())
        {
            auto pat = proc.getPattern (0);
            auto& v = pat.vel[rows[(size_t) row]][col];
            v = v > 0 ? 0 : 100;
            proc.setPattern (0, pat);
            usedOpt = -1;
        }
    }
}

//==============================================================================
// Pintura "liquid glass"
void DrumlabContent::drawBackground (Graphics& g) const
{
    const float W = (float) getWidth(), H = (float) getHeight();
    g.setGradientFill (ColourGradient (pal::umber2, 0.f, 0.f, pal::umber, W, H, false));
    g.fillAll();
    static const Colour cols[5] { pal::terracotta, pal::moss, pal::ochre, pal::clay, pal::sand };
    for (int i = 0; i < 5; ++i)       // burbujas liquidas que derivan detras del cristal
    {
        const float cx = W * (0.5f + 0.42f * std::sin (timeSec * 0.13f + (float) i * 1.7f));
        const float cy = H * (0.5f + 0.42f * std::cos (timeSec * 0.11f + (float) i * 2.3f));
        const float rad = 240.f + 40.f * std::sin (timeSec * 0.2f + (float) i);
        g.setGradientFill (ColourGradient (cols[i].withAlpha (0.42f), cx, cy, cols[i].withAlpha (0.f), cx + rad, cy, true));
        g.fillEllipse (cx - rad, cy - rad, 2.f * rad, 2.f * rad);
    }
    g.setColour (pal::umber.withAlpha (0.3f));
    g.fillAll();
}

void DrumlabContent::drawGlass (Graphics& g, Rectangle<float> r, float radius) const
{
    for (int i = 0; i < 3; ++i)
    {
        g.setColour (Colours::black.withAlpha (0.07f));
        g.fillRoundedRectangle (r.expanded ((float) i * 3.f).translated (0.f, 4.f + (float) i * 2.f), radius + (float) i * 3.f);
    }
    g.setGradientFill (ColourGradient (pal::cream.withAlpha (0.17f), r.getX(), r.getY(), pal::cream.withAlpha (0.05f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.26f), r.getX(), r.getY(), Colours::white.withAlpha (0.f), r.getX(), r.getY() + r.getHeight() * 0.3f, false));
    g.fillRoundedRectangle (r.reduced (1.5f).withHeight (r.getHeight() * 0.3f), radius - 1.5f);
    g.setColour (pal::cream.withAlpha (0.3f));
    g.drawRoundedRectangle (r, radius, 1.2f);
}

void DrumlabContent::drawPart (Graphics& g, int part, Point<float> c, float r, float scale, float hit, bool hover) const
{
    // aparece con rebote (easeOutBack) y "late" al recibir un golpe
    const float t = jlimit (0.f, 1.f, scale);
    const float eb = 1.f + 2.70158f * std::pow (t - 1.f, 3.f) + 1.70158f * std::pow (t - 1.f, 2.f);
    r *= (scale >= 1.f ? 1.f : eb) * (1.f + 0.14f * hit);
    if (r < 1.f) return;
    const float al = jlimit (0.f, 1.f, t * 1.4f);

    if (hit > 0.03f)
    {
        const float rp = r * (1.1f + (1.f - hit) * 0.9f);
        g.setColour (pal::cream.withAlpha (hit * 0.5f));
        g.drawEllipse (c.x - rp, c.y - rp, 2.f * rp, 2.f * rp, 2.f);
    }
    g.setColour (Colours::black.withAlpha (0.28f * al));
    g.fillEllipse (c.x - r, c.y - r * 0.55f + r * 0.35f, 2.f * r, 1.5f * r);

    auto disc = [&] (Colour a, Colour b, float rr, float yy = 0.f)
    {
        g.setGradientFill (ColourGradient (a.withAlpha (al), c.x - rr * 0.4f, c.y + yy - rr * 0.5f, b.withAlpha (al), c.x + rr * 0.6f, c.y + yy + rr * 0.7f, true));
        g.fillEllipse (c.x - rr, c.y + yy - rr, 2.f * rr, 2.f * rr);
    };

    switch (part)
    {
        case Kick:
            disc (pal::terracotta.brighter (0.2f), pal::clay.darker (0.4f), r);
            g.setColour (pal::sand.withAlpha (0.9f * al));
            g.drawEllipse (c.x - r, c.y - r, 2.f * r, 2.f * r, 3.f);
            for (int i = 0; i < 8; ++i)
            {
                const float a = (float) i * MathConstants<float>::pi / 4.f;
                g.fillEllipse (c.x + std::cos (a) * r - 2.5f, c.y + std::sin (a) * r - 2.5f, 5.f, 5.f);
            }
            g.setColour (pal::cream.withAlpha (0.35f * al));
            g.drawEllipse (c.x - r * 0.55f, c.y - r * 0.55f, r * 1.1f, r * 1.1f, 1.5f);
            break;
        case Snare: case Tom:
            disc (part == Snare ? pal::cream : pal::terracotta.brighter (0.1f), part == Snare ? pal::sand : pal::clay, r);
            g.setColour (pal::sand.withAlpha (al));
            g.drawEllipse (c.x - r, c.y - r, 2.f * r, 2.f * r, 3.f);
            if (part == Snare)
            {
                g.setColour (pal::clay.withAlpha (0.5f * al));
                for (int i = 0; i < 5; ++i) g.drawLine (c.x - r * 0.8f, c.y + r * (0.2f + 0.14f * (float) i), c.x + r * 0.8f, c.y + r * (0.2f + 0.14f * (float) i), 1.f);
            }
            break;
        case HiHat: case OpenHat:
        {
            const float gap = part == OpenHat ? r * 0.55f : r * 0.12f;
            g.setColour (pal::clay.withAlpha (al));
            g.drawLine (c.x, c.y - gap - r * 0.5f, c.x, c.y + r * 1.1f, 2.f);
            disc (pal::sand, pal::ochre.darker (0.2f), r, r * 0.25f);
            g.setColour (pal::cream.withAlpha (0.4f * al));
            g.drawEllipse (c.x - r * 0.6f, c.y + r * 0.25f - r * 0.3f, r * 1.2f, r * 0.6f, 1.f);
            g.setGradientFill (ColourGradient (pal::cream.withAlpha (al), c.x - r, c.y - gap - r * 0.4f, pal::ochre.withAlpha (al), c.x + r, c.y - gap + r * 0.3f, false));
            g.fillEllipse (c.x - r, c.y - gap - r * 0.45f, 2.f * r, r * 0.9f);
            g.setColour (pal::clay.withAlpha (0.8f * al));
            g.fillEllipse (c.x - 3.f, c.y - gap - 3.f, 6.f, 6.f);
            break;
        }
        case Cymbal:
            g.setGradientFill (ColourGradient (pal::cream.withAlpha (al), c.x - r, c.y - r * 0.3f, pal::ochre.withAlpha (al), c.x + r, c.y + r * 0.3f, false));
            g.fillEllipse (c.x - r, c.y - r * 0.38f, 2.f * r, r * 0.76f);
            g.setColour (pal::clay.withAlpha (0.45f * al));
            g.drawEllipse (c.x - r * 0.72f, c.y - r * 0.27f, r * 1.44f, r * 0.54f, 1.f);
            g.drawEllipse (c.x - r * 0.42f, c.y - r * 0.16f, r * 0.84f, r * 0.32f, 1.f);
            g.setColour (pal::ochre.darker (0.2f).withAlpha (al));
            g.fillEllipse (c.x - r * 0.14f, c.y - r * 0.07f, r * 0.28f, r * 0.14f);
            break;
        case Clap:
        {
            g.setColour (pal::sand.withAlpha (al));
            for (int s = -1; s <= 1; s += 2)
            {
                Path p;
                p.addRoundedRectangle (-r * 0.22f, -r * 0.9f, r * 0.44f, r * 1.5f, r * 0.2f);
                g.fillPath (p, AffineTransform::rotation ((float) s * (0.45f - 0.35f * hit)).translated (c.x + (float) s * r * 0.15f, c.y + r * 0.2f));
            }
            g.setColour (pal::cream.withAlpha (0.6f * al));
            for (int i = -1; i <= 1; ++i) g.drawLine (c.x + (float) i * r * 0.5f, c.y - r * 1.0f, c.x + (float) i * r * 0.7f, c.y - r * 1.3f, 1.5f);
            break;
        }
        default:   // Perc: pandereta
            g.setColour (pal::sand.withAlpha (al));
            g.drawEllipse (c.x - r, c.y - r, 2.f * r, 2.f * r, 4.f);
            g.setColour (pal::cream.withAlpha (0.12f * al));
            g.fillEllipse (c.x - r, c.y - r, 2.f * r, 2.f * r);
            g.setColour (pal::ochre.withAlpha (al));
            for (int i = 0; i < 6; ++i)
            {
                const float a = (float) i * MathConstants<float>::pi / 3.f + hit * 0.8f;
                g.fillEllipse (c.x + std::cos (a) * r * 0.82f - 3.5f, c.y + std::sin (a) * r * 0.82f - 3.5f, 7.f, 7.f);
            }
            break;
    }
    if (hover)
    {
        g.setColour (pal::cream.withAlpha (0.7f));
        g.drawEllipse (c.x - r * 1.12f, c.y - r * 1.12f, 2.24f * r, 2.24f * r, 1.5f);
        g.setFont (Font (FontOptions (11.f)).boldened());
        g.drawText (partName (part), Rectangle<float> (c.x - 50.f, c.y + r * 1.15f, 100.f, 14.f), Justification::centred);
    }
}

void DrumlabContent::drawKit (Graphics& g)
{
    drawGlass (g, kitArea.toFloat(), 22.f);
    g.setColour (pal::sand);
    g.setFont (Font (FontOptions (11.f)).boldened());
    g.drawText (T (S::TitleKit), kitArea.getX() + 18, kitArea.getY() + 10, 60, 14, Justification::centredLeft);

    bool any = false;
    for (int p = 0; p < kParts; ++p) any = any || appear[(size_t) p] > 0.01f;
    if (! any)
    {
        const auto c = kitArea.toFloat().getCentre().translated (0.f, -22.f);
        const float pr = 38.f + 6.f * std::sin (timeSec * 2.f);
        g.setColour (pal::cream.withAlpha (0.18f));
        g.drawEllipse (c.x - pr, c.y - pr, 2.f * pr, 2.f * pr, 1.5f);
        g.setColour (pal::cream.withAlpha (0.75f));
        g.setFont (15.f);
        g.drawFittedText (T (S::DropHint), kitArea.withTrimmedBottom (40), Justification::centred, 2);
    }
    for (int p = 0; p < kParts; ++p)
        if (appear[(size_t) p] > 0.01f)
        {
            const auto rc = partRect (p);
            drawPart (g, p, rc.getCentre(), rc.getWidth() * 0.5f, appear[(size_t) p], hitA[(size_t) p], hoverPart == p);
        }

    // fichas: siempre visibles, para asignar / reemplazar cada parte
    for (int p = 0; p < kParts; ++p)
    {
        const auto r = chips[(size_t) p].toFloat();
        const bool has = proc.bank.has (p);
        g.setColour ((has ? pal::moss : pal::cream).withAlpha (has ? 0.5f : (hoverChip == p ? 0.2f : 0.08f)));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (pal::cream.withAlpha (has ? 0.7f : 0.3f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
        g.setColour (pal::cream.withAlpha (has ? 1.f : 0.65f));
        g.setFont (Font (FontOptions (10.f)).boldened());
        g.drawText (partShort (p), r, Justification::centred);
    }
}

void DrumlabContent::drawGrid (Graphics& g)
{
    drawGlass (g, gridArea.toFloat(), 22.f);
    g.setColour (pal::sand);
    g.setFont (Font (FontOptions (11.f)).boldened());
    g.drawText (T (S::TitlePattern), gridArea.getX() + 18, gridArea.getY() + 10, 300, 14, Justification::centredLeft);

    std::vector<int> rows;
    for (int p = 0; p < kParts; ++p) if (proc.bank.has (p)) rows.push_back (p);
    if (rows.empty())
    {
        g.setColour (pal::cream.withAlpha (0.5f));
        g.setFont (13.f);
        g.drawText (T (S::GridEmpty), gridArea, Justification::centred);
        return;
    }
    const auto pat = proc.getPattern (0);
    const float x0 = (float) gridArea.getX() + 64.f, cw = ((float) gridArea.getWidth() - 76.f) / (float) kSteps;
    const float y0 = (float) gridArea.getY() + 40.f, rh = jmin (24.f, ((float) gridArea.getHeight() - 52.f) / (float) rows.size());
    const float step = proc.playStep.load();

    for (size_t r = 0; r < rows.size(); ++r)
    {
        const int p = rows[r];
        const float y = y0 + (float) r * rh;
        g.setColour (pal::cream.withAlpha (0.8f));
        g.setFont (Font (FontOptions (10.f)).boldened());
        g.drawText (partShort (p), Rectangle<float> ((float) gridArea.getX() + 14.f, y, 46.f, rh), Justification::centredLeft);
        for (int s = 0; s < kSteps; ++s)
        {
            const auto cell = Rectangle<float> (x0 + (float) s * cw + 1.f, y + 1.5f, cw - 2.f, rh - 3.f);
            const int v = pat.vel[p][s];
            const bool beat = (s % 4 == 0);
            g.setColour (v ? Colour (pal::terracotta).interpolatedWith (pal::ochre, (float) v / 127.f).withAlpha (0.9f)
                           : pal::cream.withAlpha (beat ? 0.14f : 0.07f));
            g.fillRoundedRectangle (cell, 3.f);
            if (step >= 0.f && s == (int) step)
            {
                g.setColour (pal::cream.withAlpha (0.35f));
                g.fillRoundedRectangle (cell.expanded (1.f), 3.f);
            }
        }
    }
}

void DrumlabContent::drawAI (Graphics& g)
{
    drawGlass (g, aiPanel.toFloat(), 22.f);
    g.setColour (pal::sand);
    g.setFont (Font (FontOptions (11.f)).boldened());
    g.drawText (T (S::TitleAI), aiPanel.getX() + 20, aiPanel.getY() + 10, 120, 14, Justification::centredLeft);
    g.drawText (T (S::Creativity), 880, 98, 100, 12, Justification::centredLeft);

    g.setColour (pal::cream.withAlpha (0.8f));
    g.setFont (11.f);
    String st;
    if (! proc.brain.isReady()) st = fmt (T (S::Learning), String ((int) (proc.brain.progress() * 100.f)));
    else st = fmt (T (S::NNReady), String (proc.brain.numFeedback()));
    g.drawText (st, 556, 142, 520, 14, Justification::centredLeft);
    if (! proc.brain.isReady())
    {
        g.setColour (pal::cream.withAlpha (0.15f));
        g.fillRoundedRectangle (556.f, 158.f, 510.f, 3.f, 1.5f);
        g.setColour (pal::ochre);
        g.fillRoundedRectangle (556.f, 158.f, 510.f * proc.brain.progress(), 3.f, 1.5f);
    }

    const float step = proc.playStep.load();
    for (int i = 0; i < 3; ++i)
    {
        const auto c = cards[(size_t) i].toFloat();
        const bool used = (usedOpt == i);
        g.setColour (pal::cream.withAlpha (used ? 0.16f : 0.06f));
        g.fillRoundedRectangle (c, 16.f);
        g.setColour (used ? pal::terracotta : pal::cream.withAlpha (0.3f));
        g.drawRoundedRectangle (c, 16.f, used ? 2.f : 1.f);
        g.setColour (pal::cream);
        g.setFont (Font (FontOptions (12.f)).boldened());
        g.drawText (optTitle (i), c.getX() + 12.f, c.getY() + 8.f, c.getWidth() - 24.f, 16.f, Justification::centredLeft);

        const auto& o = opts[(size_t) i];
        if (! o.valid)
        {
            g.setColour (pal::cream.withAlpha (0.4f));
            g.setFont (11.f);
            g.drawText (T (S::PressGen), c.withTrimmedBottom (40), Justification::centred);
            continue;
        }
        std::vector<int> rows;
        for (int p = 0; p < kParts; ++p) if (proc.bank.has (p)) rows.push_back (p);
        const float x0 = c.getX() + 12.f, cw = (c.getWidth() - 24.f) / (float) kSteps;
        const float rh = jmin (9.f, 76.f / (float) jmax (1, (int) rows.size()));
        for (size_t r = 0; r < rows.size(); ++r)
            for (int s = 0; s < kSteps; ++s)
            {
                const int v = o.pat.vel[rows[r]][s];
                g.setColour (v ? pal::sand.withAlpha (0.35f + 0.65f * (float) v / 127.f) : pal::cream.withAlpha (0.07f));
                g.fillRect (x0 + (float) s * cw, c.getY() + 32.f + (float) r * rh, cw - 1.f, rh - 1.5f);
            }
        if (proc.auditionOpt.load() == i && step >= 0.f)
        {
            g.setColour (pal::cream.withAlpha (0.5f));
            g.fillRect (x0 + std::floor (step) * cw, c.getY() + 30.f, cw - 1.f, rh * (float) rows.size() + 3.f);
        }
    }
}

void DrumlabContent::drawMaster (Graphics& g)
{
    drawGlass (g, masterPanel.toFloat(), 22.f);
    g.setColour (pal::sand);
    g.setFont (Font (FontOptions (11.f)).boldened());
    if (tab == tabPartFx)   { drawPartFx (g);  return; }
    if (tab == tabAdvanced) { drawAdvanced (g); return; }
    g.drawText (T (S::TitleMaster), masterPanel.getX() + 20, masterPanel.getBottom() - 22, 520, 14, Justification::centredLeft);

    for (int i = 0; i < kMasterN; ++i)
    {
        const auto& s = mSliders[(size_t) i];
        const auto b = s.getBounds();
        g.setColour (pal::cream.withAlpha (0.85f));
        g.setFont (Font (FontOptions (10.f)).boldened());
        g.drawText (masterLabel (i), 556, b.getY(), 50, b.getHeight(), Justification::centredLeft);
        const double v = s.getValue();
        const bool db = (i <= mHigh || i == mOut);
        g.setColour (pal::cream.withAlpha (0.7f));
        g.drawText (db ? String (v, 1) + " dB" : String ((int) std::round (v)) + "%", b.getRight() + 6, b.getY(), 56, b.getHeight(), Justification::centredLeft);
    }

    // chat
    g.setColour (pal::cream.withAlpha (0.06f));
    g.fillRoundedRectangle (chatArea.toFloat().expanded (4.f), 14.f);
    g.saveState();
    g.reduceClipRegion (chatArea);
    float y = (float) chatArea.getBottom() - 4.f;
    if (thinking)
    {
        y -= 26.f;
        g.setColour (pal::cream.withAlpha (0.15f));
        g.fillRoundedRectangle ((float) chatArea.getX(), y, 64.f, 22.f, 11.f);
        for (int d = 0; d < 3; ++d)
        {
            g.setColour (pal::cream.withAlpha (0.35f + 0.55f * (0.5f + 0.5f * std::sin (timeSec * 7.f - (float) d * 0.9f))));
            g.fillEllipse ((float) chatArea.getX() + 14.f + (float) d * 14.f, y + 8.f, 6.f, 6.f);
        }
        y -= 8.f;
    }
    for (size_t k = msgs.size(); k-- > 0;)
    {
        const auto& m = msgs[k];
        y -= m.h;
        if (y + m.h < (float) chatArea.getY()) break;
        const float bw = 230.f;
        const float bx = m.user ? (float) chatArea.getRight() - bw : (float) chatArea.getX();
        g.setColour (m.user ? pal::terracotta.withAlpha (0.45f) : pal::cream.withAlpha (0.14f));
        g.fillRoundedRectangle (bx, y, bw, m.h, 12.f);
        g.setColour (pal::cream.withAlpha (0.25f));
        g.drawRoundedRectangle (bx, y, bw, m.h, 12.f, 1.f);
        m.lay.draw (g, Rectangle<float> (bx + 8.f, y + 8.f, bw - 16.f, m.h - 12.f));
        y -= 8.f;
    }
    g.restoreState();
}

void DrumlabContent::paint (Graphics& g)
{
    drawBackground (g);

    g.setColour (pal::cream);
    g.setFont (Font (FontOptions (30.f)).boldened());
    g.drawText ("DRUMLAB", 250, 14, 200, 40, Justification::centredLeft);
    g.setColour (pal::sand);
    g.setFont (11.f);
    g.drawText ("v1.2", 380, 30, 40, 14, Justification::centredLeft);
    Path chev;                                   // indica que el logo es clicable (tamano / perfil)
    chev.addTriangle (414.f, 33.f, 424.f, 33.f, 419.f, 40.f);
    g.setColour (pal::cream.withAlpha (0.7f));
    g.fillPath (chev);
    if (profile.name.isNotEmpty())
    {
        g.setColour (pal::sand.withAlpha (0.9f));
        g.drawText (profile.name, 434, 30, 160, 14, Justification::centredLeft);
    }

    const double bpm = proc.hostBpm.load() > 0.f ? (double) proc.hostBpm.load() : 0.0;
    g.setColour (pal::cream.withAlpha (0.75f));
    g.setFont (12.f);
    g.drawText (bpm > 0.0 ? fmt (T (S::HostBpm), String ((int) std::round (bpm))) : T (S::NoHost),
                getWidth() - 24 - 110 - 8 - 90 - 8 - 120 - 8 - 150, 22, 150, 28, Justification::centredRight);

    g.setColour (pal::sand);
    g.setFont (12.f);
    g.drawText (message, 24, 58, getWidth() - 48, 18, Justification::centredLeft);

    drawKit (g);
    drawGrid (g);
    drawAI (g);
    drawMaster (g);
}


//==============================================================================
// Clic en el logo: tamano de la ventana (50% - 200%, se recuerda) y perfil / idioma
void DrumlabContent::showSizeMenu()
{
    PopupMenu m, sizes;
    static const int pct[] { 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200 };
    const int cur = (int) std::round (profile.scale * 100.f);
    for (int p : pct) sizes.addItem (1000 + p, String (p) + "%", true, p == cur);
    m.addSubMenu (T (S::MenuSize), sizes);
    m.addSeparator();
    m.addItem (1, T (S::MenuProfile));
    m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (titleRect)), [this] (int r)
    {
        if (r >= 1050 && r <= 1200) { if (onScale) onScale ((float) (r - 1000) / 100.f); }
        else if (r == 1) startIntro (false);
    });
}

void DrumlabContent::startIntro (bool firstRun)
{
    Component::SafePointer<DrumlabContent> sp (this);
    intro = std::make_unique<IntroOverlay> (profile, firstRun, [sp] { if (sp != nullptr) sp->finishIntro(); });
    addAndMakeVisible (*intro);
    intro->setBounds (getLocalBounds());
    intro->toFront (true);
}

void DrumlabContent::finishIntro()
{
    intro.reset();
    setParam ("genre", (float) profile.genre);      // el genero favorito queda seleccionado
    refreshTexts();
    addMessage (false, fmt (T (S::Greeting), profile.name));
    message = {};
    repaint();
}

void DrumlabContent::refreshTexts()
{
    kitBtn.setButtonText (T (S::BtnKit));
    clearBtn.setButtonText (T (S::BtnClear));
    exportBtn.setButtonText (T (S::BtnExport));
    genBtn.setButtonText (T (S::BtnGen));
    autoBtn.setButtonText (T (S::BtnAuto));
    sendBtn.setButtonText (T (S::BtnSend));
    for (size_t i = 0; i < 3; ++i)
    {
        playBtn[i].setButtonText (T (S::BtnPlay));
        useBtn[i].setButtonText (T (S::BtnUse));
        nopeBtn[i].setButtonText (T (S::BtnNope));
    }
    chatInput.setTextToShowWhenEmpty (T (S::ChatHint), pal::cream.withAlpha (0.45f));
    tabBtn[0].setButtonText (T (S::TabMaster));
    tabBtn[1].setButtonText (T (S::TabPartFx));
    tabBtn[2].setButtonText (T (S::TabAdvanced));
    aiPartBtn.setButtonText (T (S::BtnAiPart));
    aiAllBtn.setButtonText (T (S::BtnAiAll));
    resetPartBtn.setButtonText (T (S::BtnResetPart));
    resetAllBtn.setButtonText (T (S::BtnResetAll));
    rescanBtn.setButtonText (T (S::BtnRescan));
    addFolderBtn.setButtonText (T (S::BtnAddFolder));
    downloadLink.setButtonText (T (S::AdvDownload));
    for (size_t i = 0; i < (size_t) FxRack::kSlots; ++i)
    {
        openBtn[i].setButtonText (T (S::BtnOpen));
        bypBtn[i].setButtonText (T (S::BtnBypass));
    }
}

void DrumlabContent::setTab (int t)
{
    tab = jlimit (0, 2, t);
    const bool m = tab == tabMaster, f = tab == tabPartFx, a = tab == tabAdvanced;
    autoBtn.setVisible (m);
    chatInput.setVisible (m);
    sendBtn.setVisible (m);
    for (auto& s : mSliders) s.setVisible (m);
    for (auto& s : fxSliders) s.setVisible (f);
    for (auto* b : { &aiPartBtn, &aiAllBtn, &resetPartBtn, &resetAllBtn }) b->setVisible (f);
    for (size_t i = 0; i < (size_t) FxRack::kSlots; ++i) { loadBtn[i].setVisible (a); openBtn[i].setVisible (a); bypBtn[i].setVisible (a); }
    rescanBtn.setVisible (a);
    addFolderBtn.setVisible (a);
    downloadLink.setVisible (a);
    for (size_t i = 0; i < 3; ++i) tabBtn[i].setToggleState ((int) i == tab, dontSendNotification);
    repaint();
}

void DrumlabContent::selectFxPart (int p)
{
    selFxPart = jlimit (0, kParts - 1, p);
    for (int i = 0; i < kPartFxN; ++i)
    {
        fxAtts[(size_t) i].reset();       // primero se suelta el anterior, luego se enlaza el parametro de la parte elegida
        fxAtts[(size_t) i] = std::make_unique<SliderAtt> (proc.apvts, partFxId (selFxPart, i), fxSliders[(size_t) i]);
    }
    repaint();
}

// IA de cadenas: usa el genero elegido y escucha cada sample; cada pulsacion da una variacion distinta
void DrumlabContent::aiChain (bool all)
{
    int mask = 0;
    for (int p = 0; p < kParts; ++p)
        if (proc.bank.has (p) && (all || p == selFxPart)) mask |= 1 << p;
    if (mask == 0) { message = T (S::MsgNeedSamples); return; }
    proc.generatePartChain (genreIndex(), mask, chainVariation++);
    message = all ? fmt (T (S::MsgChainAll), genreName (genreIndex()))
                  : fmt (T (S::MsgChainPart), partName (selFxPart), genreName (genreIndex()));
}

void DrumlabContent::openRackWindow (int i)
{
    const size_t k = (size_t) i;
    if (rackWin[k] != nullptr) { rackWin[k]->toFront (true); return; }
    auto* inst = proc.rack.getInstance (i);
    if (inst == nullptr) return;
    auto* ed = inst->hasEditor() ? inst->createEditorIfNeeded() : nullptr;
    if (ed == nullptr) { message = T (S::MsgNoEditor); return; }
    Component::SafePointer<DrumlabContent> sp (this);
    rackWin[k] = std::make_unique<RackWindow> (String (FxRack::slotName (i)), ed, [sp, i]
    {
        MessageManager::callAsync ([sp, i] { if (sp != nullptr) sp->rackWin[(size_t) i].reset(); });
    });
}

String DrumlabContent::slotStatusText (int i) const
{
    switch (proc.rack.getStatus (i))
    {
        case FxRack::NotFound: return proc.rack.isScanning() ? T (S::AdvScanning) : T (S::AdvNotFound);
        case FxRack::Found:    return T (S::AdvFound);
        case FxRack::Loading:  return T (S::AdvLoading);
        case FxRack::Loaded:   return T (S::AdvLoaded);
        default:
        {
            const auto msg = proc.rack.getMessage (i);
            return T (S::AdvFailed) + (msg.isNotEmpty() ? ": " + msg.substring (0, 40) : String());
        }
    }
}

void DrumlabContent::drawPartFx (Graphics& g)
{
    g.setColour (pal::sand);
    g.setFont (Font (FontOptions (11.f)).boldened());
    g.drawText (T (S::PfxTitle), masterPanel.getX() + 20, masterPanel.getBottom() - 22, 520, 14, Justification::centredLeft);

    for (int p = 0; p < kParts; ++p)             // selector de parte
    {
        const auto r = fxChips[(size_t) p].toFloat();
        const bool sel = p == selFxPart, has = proc.bank.has (p);
        g.setColour (sel ? pal::terracotta.withAlpha (0.8f) : pal::cream.withAlpha (0.1f));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (pal::cream.withAlpha (sel ? 1.f : 0.3f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
        g.setColour (pal::cream.withAlpha (has ? 0.95f : 0.4f));
        g.setFont (Font (FontOptions (11.f)).boldened());
        g.drawText (partShort (p), fxChips[(size_t) p], Justification::centred);
        if (! PartFxBank::isNeutral (proc.readPartFx (p)))      // punto: esta parte ya tiene efectos
        {
            g.setColour (pal::ochre);
            g.fillEllipse (r.getRight() - 12.f, r.getY() + 4.f, 6.f, 6.f);
        }
    }

    for (int i = 0; i < kPartFxN; ++i)
    {
        const auto& s = fxSliders[(size_t) i];
        const auto b = s.getBounds();
        g.setColour (pal::cream.withAlpha (0.85f));
        g.setFont (Font (FontOptions (10.f)).boldened());
        g.drawText (partFxLabel (i), 556, b.getY(), 50, b.getHeight(), Justification::centredLeft);
        const double v = s.getValue();
        String txt;
        if (i <= pfHigh)         txt = String (v, 1) + " dB";
        else if (i == pfFilter)  txt = std::abs (v) < 1.0 ? String ("OFF") : (v < 0 ? "LP " : "HP ") + String ((int) std::round (std::abs (v)));
        else                     txt = String ((int) std::round (v)) + "%";
        g.setColour (pal::cream.withAlpha (0.7f));
        g.drawText (txt, b.getRight() + 6, b.getY(), 56, b.getHeight(), Justification::centredLeft);
    }

    g.setColour (pal::cream.withAlpha (0.7f));
    g.setFont (Font (FontOptions (11.f)));
    g.drawFittedText (fmt (T (S::PfxHint), genreName (genreIndex())), Rectangle<int> (836, 528, 240, 100), Justification::topLeft, 7);
}

void DrumlabContent::drawAdvanced (Graphics& g)
{
    g.setColour (pal::sand);
    g.setFont (Font (FontOptions (11.f)).boldened());
    g.drawText (T (S::AdvHint), masterPanel.getX() + 20, masterPanel.getBottom() - 22, 520, 14, Justification::centredLeft);

    for (int i = 0; i < FxRack::kSlots; ++i)
    {
        const int y = 380 + i * 58;
        const auto r = Rectangle<float> (556.f, (float) y, 520.f, 52.f);
        g.setColour (pal::cream.withAlpha (0.07f));
        g.fillRoundedRectangle (r, 14.f);
        g.setColour (pal::cream.withAlpha (0.22f));
        g.drawRoundedRectangle (r, 14.f, 1.f);

        const auto status = proc.rack.getStatus (i);
        Colour c = pal::cream.withAlpha (0.5f);
        if (status == FxRack::Found || status == FxRack::Loading) c = pal::ochre;
        else if (status == FxRack::Loaded) c = pal::moss.brighter (0.7f);
        else if (status == FxRack::Failed) c = pal::terracotta;
        g.setColour (c);
        g.fillEllipse (570.f, (float) y + 21.f, 10.f, 10.f);

        g.setColour (pal::cream);
        g.setFont (Font (FontOptions (14.f)).boldened());
        g.drawText (FxRack::slotName (i), 590, y + 6, 240, 20, Justification::centredLeft);
        g.setColour (pal::sand);
        g.setFont (Font (FontOptions (11.f)));
        g.drawText (String (FxRack::slotRole (i)) + "  -  " + slotStatusText (i), 590, y + 27, 240, 18, Justification::centredLeft);
    }
}

//==============================================================================
DrumlabAudioProcessorEditor::DrumlabAudioProcessorEditor (DrumlabAudioProcessor& p)
    : AudioProcessorEditor (&p), content (p, profile, [this] (float s) { applyScale (s); })
{
    addAndMakeVisible (content);
    content.setBounds (0, 0, kBaseW, kBaseH);
    applyScale (profile.scale);
}

void DrumlabAudioProcessorEditor::applyScale (float s)
{
    scale = jlimit (0.5f, 2.f, s);
    content.setTransform (AffineTransform::scale (scale));
    setSize (roundToInt ((float) kBaseW * scale), roundToInt ((float) kBaseH * scale));
    profile.scale = scale;
    profile.save();
}
