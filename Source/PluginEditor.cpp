#include "PluginEditor.h"

#include "NameFont.h"

using namespace engraved;
using namespace engraved::colour;

namespace
{
    constexpr float w = 960.0f, h = 656.0f, railY = 54.0f, cabTop = 442.0f, shelfTop = 602.0f;
    const R slateBoard (24.0f, 170.0f, 664.0f, 260.0f), sidePanel (708.0f, 72.0f, 228.0f, 358.0f);
    const juce::Colour slate (0xff23282c), greyChalk (0xffa3a69f), greenChalk (0xffa8d0ba), redChalk (0xffe09a85), iron (0xff2b3036);
    constexpr float minDb = -110.0f, maxDb = -10.0f;
}

//==============================================================================
float QuietSpectrumView::xOf (double hz) const
{
    return (float) (std::log (juce::jlimit (20.0, 20000.0, hz) / 20.0) / std::log (1000.0)) * (float) getWidth();
}
double QuietSpectrumView::hzOf (float x) const { return 20.0 * std::pow (1000.0, juce::jlimit (0.0, 1.0, (double) x / (double) getWidth())); }
float QuietSpectrumView::yOf (float db) const
{
    return juce::jmap (juce::jlimit (minDb, maxDb, db), minDb, maxDb, (float) getHeight() - 4.0f, 4.0f);
}

void QuietSpectrumView::tick()
{
    const auto& d = proc.display();
    const int f = d.frames.load();
    if (f == lastFrames) return;
    lastFrames = f;
    for (int i = 0; i < quiet::kDisplay; ++i)
    {
        auto follow = [] (float& shown, float v, float up, float down) { shown += (v - shown) * (v > shown ? up : down); };
        follow (in[(size_t) i], d.in[(size_t) i].load(), 0.6f, 0.15f);
        follow (out[(size_t) i], d.out[(size_t) i].load(), 0.6f, 0.15f);
        noise[(size_t) i] = d.noise[(size_t) i].load();
        thresh[(size_t) i] = d.thresh[(size_t) i].load();
    }
    repaint();
}

float QuietSpectrumView::takenDb() const
{
    double before = 1.0e-12, after = 1.0e-12;
    for (int i = 0; i < quiet::kDisplay; ++i)
    {
        before += std::pow (10.0, 0.1 * (double) in[(size_t) i]);
        after  += std::pow (10.0, 0.1 * (double) out[(size_t) i]);
    }
    return (float) (10.0 * std::log10 (before / after));
}

void QuietSpectrumView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.fillAll (slate);

    // the ruled lines
    g.setFont (fonts->labelFont (14.0f));
    for (double hz : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const float x = xOf (hz);
        g.setColour (paper.withAlpha (0.13f));
        g.fillRect (x - 0.5f, 0.0f, 1.0f, b.getBottom());
        g.setColour (paper.withAlpha (0.75f));
        g.drawText (hz >= 1000.0 ? juce::String ((int) (hz / 1000.0)) + "k" : juce::String ((int) hz), R (x + 4.0f, b.getBottom() - 18.0f, 30.0f, 15.0f),
                    juce::Justification::centredLeft, false);
    }
    g.setColour (paper.withAlpha (0.10f));
    for (float db = -100.0f; db <= -20.0f; db += 20.0f) g.fillRect (0.0f, yOf (db) - 0.5f, b.getRight(), 1.0f);

    // the band that is processed: outside it the slate is hatched over
    const float lo = proc.apvts.getRawParameterValue ("low")->load(), hi = proc.apvts.getRawParameterValue ("high")->load();
    const float xl = lo <= 20.5f ? 0.0f : xOf (lo), xh = hi >= 19999.0f ? b.getRight() : xOf (hi);
    for (auto side : { R::leftTopRightBottom (0.0f, 0.0f, xl, b.getBottom()), R::leftTopRightBottom (xh, 0.0f, b.getRight(), b.getBottom()) })
    {
        if (side.getWidth() < 0.5f) continue;
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (side.getSmallestIntegerContainer());
        g.setColour (paper.withAlpha (0.16f));
        for (float x = side.getX() - b.getHeight(); x < side.getRight(); x += 9.0f) g.drawLine (x, b.getBottom(), x + b.getHeight(), 0.0f, 1.2f);
    }
    g.setColour (paper);
    if (xl > 0.0f) g.fillRect (xl - 1.0f, 0.0f, 2.0f, b.getBottom());
    if (xh < b.getRight()) g.fillRect (xh - 1.0f, 0.0f, 2.0f, b.getBottom());

    auto curve = [this] (const std::array<float, quiet::kDisplay>& v, bool closed)
    {
        juce::Path p;
        for (int i = 0; i < quiet::kDisplay; ++i)
        {
            const float x = xOf (quiet::Display::freqOf (i)), y = yOf (v[(size_t) i]);
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        if (closed) { p.lineTo ((float) getWidth(), (float) getHeight()); p.lineTo (0.0f, (float) getHeight()); p.closeSubPath(); }
        return p;
    };
    if (lastFrames > 0)
    {
        g.setColour (greyChalk.withAlpha (0.30f));
        g.fillPath (curve (in, true));
        g.setColour (greyChalk);
        g.strokePath (curve (in, false), juce::PathStrokeType (1.1f));
        g.setColour (greenChalk.withAlpha (0.35f));
        g.fillPath (curve (out, true));
        g.setColour (greenChalk);
        g.strokePath (curve (out, false), juce::PathStrokeType (2.0f));
        g.setColour (redChalk);
        g.strokePath (curve (noise, false), juce::PathStrokeType (1.8f));
        juce::Path dashed;
        const float dash[] = { 5.0f, 4.0f };
        juce::PathStrokeType (1.4f).createDashedStroke (dashed, curve (thresh, false), dash, 2);
        g.fillPath (dashed);
    }

    // legend
    auto leg = b.reduced (8.0f, 7.0f).removeFromTop (20.0f).removeFromLeft (324.0f);
    g.setColour (slate.withAlpha (0.88f)); g.fillRect (leg);
    leg.removeFromLeft (6.0f);
    g.setFont (fonts->labelFont (15.0f));
    auto item = [&] (juce::Colour colour, const juce::String& t, float width, bool dashedLine)
    {
        g.setColour (colour);
        const auto line = leg.removeFromLeft (16.0f).withSizeKeepingCentre (16.0f, 3.0f);
        if (dashedLine) { g.fillRect (line.withWidth (6.0f)); g.fillRect (line.withLeft (line.getX() + 10.0f)); }
        else g.fillRect (line);
        leg.removeFromLeft (5.0f);
        g.setColour (paper);
        g.drawText (t, leg.removeFromLeft (width), juce::Justification::centredLeft, false);
    };
    item (greyChalk, "Input", 48.0f, false);
    item (greenChalk, "Output", 55.0f, false);
    item (redChalk, "Noise", 48.0f, false);
    item (redChalk, "Threshold", 80.0f, true);

    if (proc.isLearning())
    {
        const auto note = b.withSizeKeepingCentre (430.0f, 58.0f);
        g.setColour (slate); g.fillRect (note);
        g.setColour (paper); g.drawRect (note, 1.6f);
        g.setFont (fonts->titleFont (19.0f));
        g.drawText ("Learning the noise...", note.withTrimmedBottom (27.0f).translated (0.0f, 4.0f), juce::Justification::centred, false);
        g.setFont (fonts->labelFont (16.0f));
        g.drawText ("Play only the noise, then press the button again", note.withTrimmedTop (29.0f).translated (0.0f, -3.0f), juce::Justification::centred, false);
    }
}

void QuietSpectrumView::mouseMove (const juce::MouseEvent& e)
{
    const float lo = proc.apvts.getRawParameterValue ("low")->load(), hi = proc.apvts.getRawParameterValue ("high")->load();
    const bool near = std::abs (e.position.x - xOf (lo)) < 6.0f || std::abs (e.position.x - xOf (hi)) < 6.0f;
    setMouseCursor (near ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
}

void QuietSpectrumView::mouseDown (const juce::MouseEvent& e)
{
    const float lo = proc.apvts.getRawParameterValue ("low")->load(), hi = proc.apvts.getRawParameterValue ("high")->load();
    const float dl = std::abs (e.position.x - xOf (lo)), dh = std::abs (e.position.x - xOf (hi));
    dragging = nullptr;
    if (juce::jmin (dl, dh) < 10.0f) dragging = proc.apvts.getParameter (dl < dh ? "low" : "high");
    if (dragging != nullptr) dragging->beginChangeGesture();
}

void QuietSpectrumView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging != nullptr) dragging->setValueNotifyingHost (dragging->convertTo0to1 ((float) hzOf (e.position.x)));
}

void QuietSpectrumView::mouseUp (const juce::MouseEvent&)
{
    if (dragging != nullptr) dragging->endChangeGesture();
    dragging = nullptr;
}

//==============================================================================
void ClapperView::set (float hush)
{
    const float target = 1.0f - hush;
    if (std::abs (target - open) < 0.003f) return;
    open += (target - open) * 0.4f;
    repaint();
}

void ClapperView::paint (juce::Graphics& g)
{
    constexpr float thick = 23.0f;
    const float len = (float) getWidth() - 6.0f, foot = (float) getHeight() - 2.0f;
    auto stick = [&] (float lean, juce::AffineTransform move)
    {
        const auto shape = box ({ 3.0f, foot - thick, len, thick });
        juce::Graphics::ScopedSaveState save (g);
        g.addTransform (move);
        g.setColour (paper); g.fillPath (shape);
        {
            juce::Graphics::ScopedSaveState inner (g);
            g.reduceClipRegion (shape);
            g.setColour (slate);
            for (float x = -20.0f; x < len + 40.0f; x += 74.0f)
            {
                juce::Path bar;
                bar.addQuadrilateral (x, foot + 1.0f, x + 37.0f, foot + 1.0f, x + 37.0f + lean, foot - thick - 1.0f, x + lean, foot - thick - 1.0f);
                g.fillPath (bar);
            }
            g.setColour (ink);
            for (float y = foot - thick + 3.0f; y < foot; y += 3.6f) cutLine (g, { len - 26.0f, y }, { len + 8.0f, y }, 1.9f);
        }
        g.setColour (ink); g.strokePath (shape, juce::PathStrokeType (2.6f));
    };
    const P hinge (18.0f, foot - thick);
    stick (22.0f, {});
    stick (-22.0f, juce::AffineTransform::translation (0.0f, -thick - 1.0f).rotated (-open * 0.095f, hinge.x, hinge.y));

    // the brass hinge that holds the two together
    juce::Path plate; plate.addRoundedRectangle (6.0f, foot - thick * 1.72f, 27.0f, thick * 1.44f, 4.0f);
    inked (g, plate, brass, 2.2f, 0.4f, 3.2f);
    drawScrew (g, hinge.translated (1.0f, 0.0f), 5.0f, 0.6f);
}

//==============================================================================
void SignView::set (float hush, bool isLearning)
{
    const float next = isLearning ? 1.0f : hush;
    if (std::abs (next - glow) < 0.004f && learning == isLearning) return;
    glow = next; learning = isLearning;
    repaint();
}

void SignView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto lit = learning ? hot : light;
    for (float x : { b.getWidth() * 0.27f, b.getWidth() * 0.73f }) inked (g, box ({ x - 3.0f, 0.0f, 6.0f, 16.0f }), iron, 1.4f, 0.0f);
    const auto housing = b.withTrimmedTop (14.0f).reduced (8.0f, 8.0f);
    if (glow > 0.01f)       // the light it throws on the panel
        for (int i = 4; i > 0; --i)
        {
            g.setColour (lit.withAlpha (0.13f * glow));
            g.fillRoundedRectangle (housing.expanded (2.0f * (float) i), 7.0f + 2.0f * (float) i);
        }
    inked (g, box (housing, 6.0f), iron, 2.4f, 0.0f);
    const auto glass = housing.reduced (7.0f);
    const auto dark = juce::Colour (0xff6d6a5c);
    g.setColour (dark.interpolatedWith (lit, glow));
    g.fillRoundedRectangle (glass, 3.0f);
    if (glow > 0.01f)
    {
        g.setGradientFill (juce::ColourGradient (paper.withAlpha (0.55f * glow), glass.getCentre(), paper.withAlpha (0.0f), glass.getCentre().translated (glass.getWidth() * 0.5f, 0), true));
        g.fillRoundedRectangle (glass, 3.0f);
    }
    g.setColour (ink); g.drawRoundedRectangle (glass, 3.0f, 1.6f);
    g.setFont (fonts->titleFont (27.0f));
    g.setColour (learning ? paper : ink);
    g.drawText (learning ? "Listening" : "Quiet Please", glass, juce::Justification::centred, false);
}

//==============================================================================
QuietEditor::QuietEditor (QuietProcessor& p)
    : AudioProcessorEditor (&p), processor (p), spectrum (p)
{
    nameFace = juce::Typeface::createSystemTypefaceFor (nameplate::font, sizeof nameplate::font);
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);     // so the controls have it as they are made
    content.setInterceptsMouseClicks (false, true);
    content.addAndMakeVisible (spectrum);
    content.addAndMakeVisible (clapper);
    content.addAndMakeVisible (sign);

    setupKnob (reduction,   "reduction",   "Reduction",   " dB");
    setupKnob (sensitivity, "sensitivity", "Sensitivity", " dB");
    setupKnob (release,     "release",     "Release",     " ms");
    setupKnob (smoothing,   "smoothing",   "Smoothing",   " %");
    setupKnob (low,         "low",         "Low",         "");
    setupKnob (high,        "high",        "High",        "");
    setupKnob (mix,         "mix",         "Mix",         " %");
    setupKnob (output,      "output",      "Output",      " dB");
    reduction.s.setTooltip ("How far the noise is turned down");
    sensitivity.s.setTooltip ("How far above the noise a sound must be to pass untouched. Higher removes more (and risks the quiet parts of the source)");
    release.s.setTooltip ("How fast a frequency closes again after a sound stops: longer keeps tails and reverb, shorter is tighter");
    smoothing.s.setTooltip ("Smooths the reduction to avoid watery, twittering artefacts. Lower reacts faster");
    low.s.setTooltip ("Only frequencies above this are processed (20 Hz = no limit). You can also drag the edge on the spectrum");
    high.s.setTooltip ("Only frequencies below this are processed (20 kHz = no limit). You can also drag the edge on the spectrum");

    learnBtn.setClickingTogglesState (true);
    learnBtn.setColour (juce::TextButton::buttonOnColourId, light);
    learnBtn.setTooltip ("Press, play a few seconds of only the noise (hum, hiss, room tone), press again. The print is saved with the session");
    learnBtn.onClick = [this] { processor.setLearning (learnBtn.getToggleState()); };
    content.addAndMakeVisible (learnBtn);
    clearBtn.setTooltip ("Forget the noise print (Adaptive keeps working)");
    clearBtn.onClick = [this] { learnBtn.setToggleState (false, juce::dontSendNotification); processor.setLearning (false); processor.clearPrint(); };
    content.addAndMakeVisible (clearBtn);
    printLabel.setFont (look.fonts->labelFont (15.0f));
    printLabel.setJustificationType (juce::Justification::centred);
    content.addAndMakeVisible (printLabel);
    meterLabel.setFont (look.fonts->titleFont (25.0f));
    meterLabel.setJustificationType (juce::Justification::centred);
    meterLabel.setTooltip ("Average reduction across the band right now");
    content.addAndMakeVisible (meterLabel);

    for (int i = 0; i < quiet::kNumModes; ++i) modeBox.addItem (quiet::modeName (i), i + 1);
    modeBox.setTooltip ("Noise print: what you learned.  Adaptive: follows the quietest level in each band by itself (good for "
                        "changing noise; very long held notes can slowly be taken for noise).  Print + adaptive: the louder of the two");
    content.addAndMakeVisible (modeBox);
    modeAtt = std::make_unique<CA> (processor.apvts, "mode", modeBox);

    linkBtn.setTooltip ("Both sides get the same reduction, so the stereo image does not move");
    listenBtn.setTooltip ("Hear only what is being removed: if you hear the source in it, lower Sensitivity or Reduction");
    content.addAndMakeVisible (linkBtn);
    content.addAndMakeVisible (listenBtn);
    linkAtt = std::make_unique<BA> (processor.apvts, "link", linkBtn);
    listenAtt = std::make_unique<BA> (processor.apvts, "listen", listenBtn);

    {
        juce::StringArray factory;
        for (int i = 0; i < processor.getNumPresets(); ++i) factory.add (processor.getPresetName (i));
        presets = std::make_unique<ufx::PresetBar> (processor, "Quiet On The Set", factory, [this] (int i) { processor.applyPreset (i); });
        content.addAndMakeVisible (*presets);
    }

    addAndMakeVisible (content);
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (baseW * 2 / 3, baseH * 2 / 3, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    timerCallback();
    startTimerHz (30);
}

QuietEditor::~QuietEditor()
{
    stopTimer();
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void QuietEditor::timerCallback()
{
    // The first time the window is really on screen, bring it to the front: in the standalone app the whole window, inside
    // The Workshop the effect panel above its neighbours. In a plugin host the host owns the window, so it is left alone.
    if (! broughtToFront && isShowing())
    {
        broughtToFront = true;
        toFront (false);
        if (processor.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
            if (auto* top = getTopLevelComponent())
            {
                top->toFront (true);
                if (auto* peer = top->getPeer()) peer->grabFocus();
            }
    }

    spectrum.tick();
    const bool learning = processor.isLearning();
    if (learnBtn.getToggleState() != learning) learnBtn.setToggleState (learning, juce::dontSendNotification);
    learnBtn.setButtonText (learning ? ((++blink / 15) % 2 ? "Stop" : "Learning") : "Learn");
    printLabel.setText (learning ? "Listening to the noise..."
                                 : (processor.hasPrint() ? "Noise print stored" : "No noise print (Adaptive in use)"),
                        juce::dontSendNotification);
    const float r = processor.display().reductionDb.load();
    shownReduction += (r - shownReduction) * 0.2f;
    meterLabel.setText ("-" + juce::String (shownReduction, 1) + " dB", juce::dontSendNotification);
    // how far the sound as a whole is being turned down: next to nothing while someone plays, most of the reduction asked
    // for once only the noise is left
    const float asked = processor.apvts.getRawParameterValue ("reduction")->load();
    const float hush = asked < 0.1f ? 0.0f : juce::jlimit (0.0f, 1.0f, spectrum.takenDb() / (asked * 0.65f));
    clapper.set (hush);
    sign.set (hush, learning);
}

void QuietEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& title, const juce::String& suffix)
{
    content.addAndMakeVisible (k.s);      // first, so its value box is made with our colours
    k.s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
    k.s.setTextValueSuffix (suffix);
    k.l.setText (title, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setFont (look.fonts->titleFont (17.0f));
    content.addAndMakeVisible (k.l);
    k.att = std::make_unique<SA> (processor.apvts, id, k.s);
}

void QuietEditor::drawStill (juce::Graphics& g)
{
    const Room room { w, h, railY, shelfTop };
    drawWall (g, look.theme, room);
    drawShelf (g, *look.fonts, room, "Noise Reduction");
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (nameFace).withHeight (36.0f)));
    g.drawText ("Quiet On The Set", R (22, 5, 330, 44), juce::Justification::centredLeft, false);

    drawCabinet (g, look.theme.cabinet, sidePanel);
    drawCabinet (g, look.theme.cabinet, { 24.0f, cabTop, w - 48.0f, shelfTop - cabTop });
    g.setColour (ink);   g.fillRoundedRectangle (slateBoard.translated (3.0f, 2.0f), 3.0f);
    g.setColour (wood);  g.fillRoundedRectangle (slateBoard, 3.0f);
    g.setColour (ink);   g.drawRoundedRectangle (slateBoard, 3.0f, 2.6f);
    g.drawRect (slateBoard.reduced (6.0f), 2.0f);
}

void QuietEditor::paint (juce::Graphics& g)
{
    g.addTransform (content.getTransform());
    scene.paint (g, baseW, baseH, [this] (juce::Graphics& ig) { drawStill (ig); });
}

void QuietEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    content.setBounds (0, 0, baseW, baseH);

    presets->setBounds (baseW - 20 - 350, 12, 350, 28);
    modeBox.setBounds (baseW - 380 - 170, 12, 170, 28);

    clapper.setBounds (22, 56, 672, 116);
    spectrum.setBounds (slateBoard.reduced (7.0f).toNearestInt());

    const int x = (int) sidePanel.getX() + 16, pw = (int) sidePanel.getWidth() - 32;
    sign.setBounds (x - 6, 78, pw + 12, 106);
    meterLabel.setBounds (x, 190, pw, 34);
    learnBtn.setBounds (x, 240, 96, 32);
    clearBtn.setBounds (x + 104, 240, pw - 104, 32);
    printLabel.setBounds (x - 8, 278, pw + 16, 22);
    linkBtn.setBounds (x + 6, 322, pw - 6, 30);
    listenBtn.setBounds (x + 6, 364, pw - 6, 30);

    auto r = juce::Rectangle<int> (40, (int) cabTop + 10, baseW - 80, (int) (shelfTop - cabTop) - 18);
    const int cw = r.getWidth() / 8;
    for (Knob* k : { &reduction, &sensitivity, &release, &smoothing, &low, &high, &mix, &output })
    {
        auto cell = r.removeFromLeft (cw);
        k->l.setBounds (cell.removeFromTop (20));
        k->s.setBounds (cell);
    }
}
