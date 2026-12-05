#pragma once
#include "PluginProcessor.h"
#include "ChatEngine.h"
#include "Palette.h"
#include "Profile.h"
#include "Strings.h"
#include "IntroOverlay.h"


// Estilo "liquid glass": botones y controles translucidos con brillo superior, tonos tierra
struct GlassLAF : public juce::LookAndFeel_V4
{
    GlassLAF()
    {
        setColour (juce::TextButton::buttonColourId, pal::terracotta);
        setColour (juce::ComboBox::textColourId, pal::cream);
        setColour (juce::PopupMenu::backgroundColourId, pal::umber2);
        setColour (juce::PopupMenu::textColourId, pal::cream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, pal::terracotta);
        setColour (juce::PopupMenu::highlightedTextColourId, pal::cream);
        setColour (juce::TextEditor::backgroundColourId, pal::cream.withAlpha (0.08f));
        setColour (juce::TextEditor::textColourId, pal::cream);
        setColour (juce::TextEditor::outlineColourId, pal::cream.withAlpha (0.3f));
        setColour (juce::TextEditor::focusedOutlineColourId, pal::terracotta);
        setColour (juce::CaretComponent::caretColourId, pal::cream);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float rad = r.getHeight() * 0.5f;
        float a = b.isEnabled() ? (down ? 0.34f : (over ? 0.26f : 0.16f)) : 0.06f;
        if (b.getToggleState()) a += 0.2f;
        const auto tint = b.findColour (juce::TextButton::buttonColourId);
        g.setGradientFill (juce::ColourGradient (tint.withAlpha (a + 0.12f), r.getX(), r.getY(), tint.withAlpha (a * 0.4f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, rad);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), r.getX(), r.getY(),
                                                 juce::Colours::white.withAlpha (0.f), r.getX(), r.getY() + r.getHeight() * 0.5f, false));
        g.fillRoundedRectangle (r.reduced (1.5f).withHeight (r.getHeight() * 0.5f), rad - 1.5f);
        g.setColour (pal::cream.withAlpha (0.35f));
        g.drawRoundedRectangle (r, rad, 1.f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (pal::cream.withAlpha (b.isEnabled() ? 1.f : 0.4f));
        g.setFont (juce::Font (juce::FontOptions (12.f)).boldened());
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        auto r = juce::Rectangle<float> (0.5f, 0.5f, (float) w - 1.f, (float) h - 1.f);
        g.setGradientFill (juce::ColourGradient (pal::cream.withAlpha (0.2f), 0.f, 0.f, pal::cream.withAlpha (0.07f), 0.f, (float) h, false));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (pal::cream.withAlpha (0.35f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.f);
        juce::Path p;
        p.addTriangle ((float) w - 22.f, (float) h * 0.4f, (float) w - 12.f, (float) h * 0.4f, (float) w - 17.f, (float) h * 0.62f);
        g.setColour (pal::cream);
        g.fillPath (p);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        g.setColour (pal::cream.withAlpha (0.22f));
        g.fillRoundedRectangle ((float) x, cy - 2.f, (float) w, 4.f, 2.f);
        g.setGradientFill (juce::ColourGradient (pal::ochre, (float) x, cy, pal::terracotta, (float) x + (float) w, cy, false));
        g.fillRoundedRectangle ((float) x, cy - 2.f, pos - (float) x, 4.f, 2.f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.9f), pos - 4.f, cy - 6.f, pal::sand.withAlpha (0.6f), pos + 5.f, cy + 7.f, false));
        g.fillEllipse (pos - 7.f, cy - 7.f, 14.f, 14.f);
        g.setColour (pal::cream.withAlpha (0.6f));
        g.drawEllipse (pos - 7.f, cy - 7.f, 14.f, 14.f, 1.f);
    }
};

// Zona desde la que se arrastran los WAV exportados hacia el playlist de FL Studio
class DragPad : public juce::Component
{
public:
    std::function<void()> onDragStart;
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.f);
        g.setColour (pal::moss.withAlpha (0.35f));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (pal::cream.withAlpha (0.8f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
        g.setFont (juce::Font (juce::FontOptions (12.f)).boldened());
        g.drawText ("DRAG TO FL", getLocalBounds(), juce::Justification::centred);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getDistanceFromDragStart() > 5 && onDragStart) onDragStart(); }
    juce::MouseCursor getMouseCursor() override { return juce::MouseCursor::DraggingHandCursor; }
};

// Ventana flotante que muestra la interfaz de un plugin alojado (pestana AVANZADO)
class RackWindow : public juce::DocumentWindow
{
public:
    RackWindow (const juce::String& name, juce::AudioProcessorEditor* ed, std::function<void()> onClose)
        : juce::DocumentWindow (name, pal::umber2, juce::DocumentWindow::closeButton), closeCb (std::move (onClose))
    {
        setUsingNativeTitleBar (true);
        setContentOwned (ed, true);
        setResizable (ed->isResizable(), false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }
    void closeButtonPressed() override { if (closeCb) closeCb(); }

private:
    std::function<void()> closeCb;
};

// Contenido de la interfaz (tamano base 1120x700). El editor lo escala entre 50% y 200%.
class DrumlabContent : public juce::Component,
                       public juce::FileDragAndDropTarget,
                       public juce::DragAndDropContainer,
                       private juce::Timer
{
public:
    DrumlabContent (DrumlabAudioProcessor&, Profile&, std::function<void(float)> onScaleChange);
    ~DrumlabContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    enum Tab { tabMaster = 0, tabPartFx, tabAdvanced };
    struct Opt { bool valid = false; dl::Pattern pat; };
    struct Msg { bool user = false; juce::String text; juce::TextLayout lay; float h = 0.f; };

    void timerCallback() override;
    void setParam (const juce::String& id, float v);
    void showSizeMenu();
    void setTab (int t);
    void selectFxPart (int p);
    void aiChain (bool all);
    void openRackWindow (int i);
    juce::String slotStatusText (int i) const;
    void drawPartFx (juce::Graphics& g);
    void drawAdvanced (juce::Graphics& g);
    void startIntro (bool firstRun);
    void finishIntro();
    void refreshTexts();
    juce::String T (S id) const { return tr (id, profile.lang); }
    juce::String optTitle (int i) const { return T (i == 0 ? S::OptA : (i == 1 ? S::OptB : S::OptC)); }

    // pintura
    void drawGlass (juce::Graphics& g, juce::Rectangle<float> r, float radius) const;
    void drawBackground (juce::Graphics& g) const;
    void drawKit (juce::Graphics& g);
    void drawPart (juce::Graphics& g, int part, juce::Point<float> c, float r, float scale, float hit, bool hover) const;
    void drawGrid (juce::Graphics& g);
    void drawAI (juce::Graphics& g);
    void drawMaster (juce::Graphics& g);
    juce::Rectangle<float> partRect (int p) const;

    // acciones
    void generate();
    void useOption (int i);
    void rejectOption (int i);
    void sendChat();
    void addMessage (bool user, const juce::String& text);
    void assignDropped (const juce::File& f, int targetPart);
    void showExportMenu();
    void startExportTo (const juce::File& target, bool stems, bool forDrag);
    juce::String baseName() const;
    int  exportBars() const;
    int  genreIndex() const;

    DrumlabAudioProcessor& proc;
    Profile& profile;
    std::function<void(float)> onScale;
    std::unique_ptr<IntroOverlay> intro;
    juce::Rectangle<int> titleRect;
    GlassLAF laf;

    juce::TextButton kitBtn, clearBtn, exportBtn, seqBtn, genBtn, autoBtn, sendBtn;
    std::array<juce::TextButton, 3> playBtn, useBtn, nopeBtn;
    juce::ComboBox genreBox;
    juce::Slider creativity;
    std::array<juce::Slider, dl::kMasterN> mSliders;
    std::array<std::unique_ptr<SliderAtt>, dl::kMasterN> mAtts;
    std::unique_ptr<SliderAtt> crAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> genreAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> seqAtt;
    juce::TextEditor chatInput;
    DragPad dragPad;
    std::unique_ptr<juce::FileChooser> chooser;

    // pestanas del panel inferior: MASTER / FX POR PARTE / AVANZADO
    int tab = 0, selFxPart = 0, chainVariation = 0, lastChainRev = 0;
    std::array<juce::TextButton, 3> tabBtn;
    std::array<juce::Slider, dl::kPartFxN> fxSliders;
    std::array<std::unique_ptr<SliderAtt>, dl::kPartFxN> fxAtts;
    std::array<juce::Rectangle<int>, 8> fxChips;
    juce::TextButton aiPartBtn, aiAllBtn, resetPartBtn, resetAllBtn, rescanBtn, addFolderBtn;
    std::array<juce::TextButton, FxRack::kSlots> loadBtn, openBtn, bypBtn;
    std::array<std::unique_ptr<ButtonAtt>, FxRack::kSlots> bypAtts;
    juce::HyperlinkButton downloadLink;
    std::array<std::unique_ptr<RackWindow>, FxRack::kSlots> rackWin;

    std::array<Opt, 3> opts;
    int usedOpt = -1;
    std::vector<Msg> msgs;
    bool thinking = false, chatUsed = false, morphing = false, exportForDrag = false;
    juce::uint32 thinkEnd = 0, morphStart = 0;
    dl::ChatResult pendingChat;
    dl::MasterSettings morphFrom, morphTo;

    float timeSec = 0.f;
    std::array<float, 8> appear {}, hitA {};
    int hoverPart = -1, hoverChip = -1;
    juce::String message;
    int lastExportSerial = 0, lastMasterRev = 0;
    juce::Array<juce::File> dragFiles;

    juce::Rectangle<int> kitArea, gridArea, aiPanel, masterPanel, chatArea;
    std::array<juce::Rectangle<int>, 8> chips;
    std::array<juce::Rectangle<int>, 3> cards;
};

// Ventana del plugin: contiene el contenido y lo escala (50% a 200%); el tamano se guarda en el perfil.
class DrumlabAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DrumlabAudioProcessorEditor (DrumlabAudioProcessor&);
    void resized() override {}

private:
    static constexpr int kBaseW = 1120, kBaseH = 700;
    void applyScale (float s);

    Profile profile;
    DrumlabContent content;
    float scale = 1.f;
};
