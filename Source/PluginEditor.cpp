#include "PluginEditor.h"
#include "Presets.h"

using namespace lumora::ui;

static juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

// ============================================================== Look
Look::Look()
{
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Colours::text);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff221c40));
    setColour (juce::ComboBox::textColourId, Colours::text);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3166));
    setColour (juce::ComboBox::arrowColourId, Colours::dim);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1b1633));
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a2f70));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff221c40));
    setColour (juce::TextButton::textColourOffId, Colours::text);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff221c40));
    setColour (juce::TextEditor::textColourId, Colours::text);
    setColour (juce::TextEditor::highlightColourId, juce::Colour (0xff3a2f70));
    setColour (juce::CaretComponent::caretColourId, Colours::text);
}

juce::Label* Look::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (font (12.0f));
    l->setColour (juce::Label::textColourId, Colours::dim);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    return l;
}

void Look::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);
    const bool big = s.getProperties()["big"];
    auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (big ? 10.0f : 4.0f);
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float thick = big ? 9.0f : juce::jmax (3.0f, r * 0.14f);
    const float angle = start + pos * (end - start);

    if (big)
    {
        const float glow = (float) (double) s.getProperties()["glow"];
        for (int i = 4; i > 0; --i)
        {
            g.setColour (accent.withAlpha (0.05f + 0.1f * glow));
            g.fillEllipse (juce::Rectangle<float> (r * 2.0f + (float) i * 7.0f, r * 2.0f + (float) i * 7.0f).withCentre (c));
        }
    }

    juce::Path track;
    track.addCentredArc (c.x, c.y, r - thick * 0.5f, r - thick * 0.5f, 0.0f, start, end, true);
    g.setColour (juce::Colours::white.withAlpha (0.1f));
    g.strokePath (track, { thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });

    if (pos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (c.x, c.y, r - thick * 0.5f, r - thick * 0.5f, 0.0f, start, angle, true);
        if (big)
            g.setGradientFill (juce::ColourGradient (Colours::drive, c.x - r, c.y + r, Colours::grains, c.x + r, c.y - r, false));
        else
            g.setColour (accent);
        g.strokePath (value, { thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
    }

    const float inner = r - thick * 1.7f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff312a58), c.x, c.y - inner, juce::Colour (0xff141127), c.x, c.y + inner, false));
    g.fillEllipse (juce::Rectangle<float> (inner * 2.0f, inner * 2.0f).withCentre (c));
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (juce::Rectangle<float> (inner * 2.0f, inner * 2.0f).withCentre (c), 1.0f);

    const auto tip = c.getPointOnCircumference (inner * 0.72f, angle);
    g.setColour (Colours::text);
    g.fillEllipse (juce::Rectangle<float> (big ? 9.0f : 5.0f, big ? 9.0f : 5.0f).withCentre (tip));
}

void Look::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    const auto accent = b.findColour (juce::ToggleButton::tickColourId);
    const bool onState = b.getToggleState();
    auto area = b.getLocalBounds().toFloat().reduced (1.0f);

    if (b.getProperties()["power"])
    {
        auto c = area.getCentre();
        float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 1.0f;
        g.setColour (onState ? accent : Colours::dim.withAlpha (highlighted ? 0.8f : 0.5f));
        if (onState)
        {
            g.setColour (accent.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
            g.setColour (accent);
        }
        juce::Path p;
        p.addCentredArc (c.x, c.y, r * 0.55f, r * 0.55f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.drawLine (c.x, c.y - r * 0.7f, c.x, c.y - r * 0.1f, 1.8f);
        return;
    }

    // pill toggle (Freeze)
    g.setColour (onState ? accent : juce::Colour (0xff221c40));
    g.fillRoundedRectangle (area, area.getHeight() * 0.5f);
    g.setColour (onState ? Colours::bg1 : (highlighted ? Colours::text : Colours::dim));
    g.setFont (font (11.5f, true));
    g.drawText (b.getButtonText(), area, juce::Justification::centred);
}

void Look::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto area = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (area, 7.0f);
    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (area, 7.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (Colours::dim);
    g.fillPath (arrow);
}

juce::Font Look::getComboBoxFont (juce::ComboBox&) { return font (13.5f); }

// ============================================================== Knob
Knob::Knob (APVTS& st, const char* id, const juce::String& label, juce::Colour accent, bool big) : isBig (big)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, big ? 20 : 16);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxTextColourId, big ? Colours::text : Colours::dim);
    slider.getProperties().set ("big", big);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (slider);
    attachment = std::make_unique<APVTS::SliderAttachment> (st, id, slider);
    slider.setDoubleClickReturnValue (true, slider.getValue());
    if (auto* prm = st.getParameter (id))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));

    name.setText (label, juce::dontSendNotification);
    name.setFont (font (big ? 15.0f : 12.5f, true));
    name.setJustificationType (juce::Justification::centred);
    name.setColour (juce::Label::textColourId, big ? Colours::text : Colours::text.withAlpha (0.85f));
    name.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (name);
}

void Knob::resized()
{
    // Keep label, dial and value together and centred in the cell.
    const int labelH = isBig ? 22 : 16, textH = isBig ? 22 : 18;
    auto b = getLocalBounds();
    const int dial = juce::jmax (24, juce::jmin (b.getWidth() - 8, b.getHeight() - labelH - textH, isBig ? 210 : 76));
    auto block = b.withSizeKeepingCentre (b.getWidth(), labelH + dial + textH);
    name.setBounds (block.removeFromTop (labelH));
    slider.setBounds (block);
}

// ============================================================== Choice
Choice::Choice (APVTS& st, const char* id, const juce::String& label)
{
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id)))
        box.addItemList (c->choices, 1);
    addAndMakeVisible (box);
    attachment = std::make_unique<APVTS::ComboBoxAttachment> (st, id, box);
    name.setText (label, juce::dontSendNotification);
    name.setFont (font (12.5f, true));
    name.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (name);
}

void Choice::resized()
{
    auto b = getLocalBounds();
    name.setBounds (b.removeFromTop (16));
    box.setBounds (b.withSizeKeepingCentre (juce::jmin (b.getWidth() - 4, 110), 28));
}

// ============================================================== Panel
Panel::Panel (APVTS& st, const juce::String& t, juce::Colour a, const char* on, int cols)
    : state (st), title (t), accent (a), onId (on), columns (cols)
{
    power.getProperties().set ("power", true);
    power.setColour (juce::ToggleButton::tickColourId, accent);
    power.setTooltip ("Switch " + title + " on or off");
    addAndMakeVisible (power);
    powerAttachment = std::make_unique<APVTS::ButtonAttachment> (st, on, power);
}

void Panel::addHeaderToggle (APVTS& st, const char* id, const juce::String& text)
{
    headerToggle = std::make_unique<juce::ToggleButton> (text);
    headerToggle->setColour (juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible (*headerToggle);
    headerAttachment = std::make_unique<APVTS::ButtonAttachment> (st, id, *headerToggle);
}

void Panel::addHeaderChoice (APVTS& st, const char* id, int width)
{
    headerChoiceWidth = width;
    headerChoice = std::make_unique<juce::ComboBox>();
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (st.getParameter (id)))
        headerChoice->addItemList (c->choices, 1);
    addAndMakeVisible (*headerChoice);
    headerChoiceAttachment = std::make_unique<APVTS::ComboBoxAttachment> (st, id, *headerChoice);
}

void Panel::refresh()
{
    const bool onState = state.getRawParameterValue (onId)->load() > 0.5f;
    if (onState == lastOn) return;
    lastOn = onState;
    for (auto& c : items) c->setAlpha (onState ? 1.0f : 0.4f);
    if (headerChoice) headerChoice->setAlpha (onState ? 1.0f : 0.4f);
    repaint();
}

void Panel::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Colours::panel.withAlpha (0.82f));
    g.fillRoundedRectangle (b, 14.0f);
    g.setColour (lastOn ? accent.withAlpha (0.45f) : juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (b, 14.0f, 1.2f);
    if (lastOn)
    {
        g.setColour (accent.withAlpha (0.9f));
        g.fillRoundedRectangle (b.getX() + 14.0f, b.getY(), 34.0f, 3.0f, 1.5f);
    }
    g.setColour (lastOn ? Colours::text : Colours::dim);
    g.setFont (font (14.0f, true));
    g.drawText (title.toUpperCase(), juce::Rectangle<float> (44.0f, 10.0f, b.getWidth() - 50.0f, 22.0f), juce::Justification::centredLeft);
}

void Panel::resized()
{
    auto b = getLocalBounds().reduced (10, 8);
    auto head = b.removeFromTop (28);
    power.setBounds (head.removeFromLeft (26).withSizeKeepingCentre (24, 24));
    if (headerToggle)
        headerToggle->setBounds (head.removeFromRight (76).withSizeKeepingCentre (72, 22));
    if (headerChoice)
        headerChoice->setBounds (head.removeFromRight (headerChoiceWidth + 4).withSizeKeepingCentre (headerChoiceWidth, 24));
    b.removeFromTop (4);

    const int n = (int) items.size();
    if (n == 0) return;
    const int rows = (n + columns - 1) / columns;
    const int cw = b.getWidth() / columns, rh = b.getHeight() / rows;
    for (int i = 0; i < n; ++i)
        items[(size_t) i]->setBounds (b.getX() + (i % columns) * cw, b.getY() + (i / columns) * rh, cw, rh);
}

// ============================================================== Editor
LumoraEditor::LumoraEditor (LumoraProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    auto& st = proc.apvts;

    vibe = std::make_unique<Knob> (st, ID::vibe, "VIBE", Colours::vibe, true);
    mix  = std::make_unique<Knob> (st, ID::mix, "Mix", Colours::tone);
    out  = std::make_unique<Knob> (st, ID::out, "Output", Colours::tone);
    for (auto* k : { vibe.get(), mix.get(), out.get() }) addAndMakeVisible (*k);

    auto knob = [&] (const char* id, const char* label, juce::Colour c) { return std::make_unique<Knob> (st, id, label, c); };

    auto noise = std::make_unique<Panel> (st, "Atmos", Colours::noise, ID::noiseOn, 1);
    noise->add (knob (ID::noiseAmt, "Amount", Colours::noise));
    noise->addHeaderChoice (st, ID::noiseType, 70);

    auto wob = std::make_unique<Panel> (st, "Drift", Colours::wobble, ID::wobOn, 2);
    wob->add (knob (ID::wobAmt, "Amount", Colours::wobble));
    wob->add (knob (ID::wobRate, "Rate", Colours::wobble));

    auto drv = std::make_unique<Panel> (st, "Drive", Colours::drive, ID::drvOn, 2);
    drv->add (knob (ID::drvAmt, "Amount", Colours::drive));
    drv->add (knob (ID::drvTone, "Tone", Colours::drive));
    drv->addHeaderChoice (st, ID::drvMode);

    auto crs = std::make_unique<Panel> (st, "Shadow", Colours::crush, ID::shdOn, 3);
    crs->add (knob (ID::shdSub, "Sub", Colours::crush));
    crs->add (knob (ID::shdRing, "Ring", Colours::crush));
    crs->add (knob (ID::shdFreq, "Freq", Colours::crush));

    auto grn = std::make_unique<Panel> (st, "Grains", Colours::grains, ID::grnOn, 4);
    grn->add (knob (ID::grnMix, "Mix", Colours::grains));
    grn->add (knob (ID::grnSize, "Size", Colours::grains));
    grn->add (knob (ID::grnDens, "Density", Colours::grains));
    grn->add (knob (ID::grnPitch, "Pitch", Colours::grains));
    grn->add (knob (ID::grnSpray, "Spray", Colours::grains));
    grn->add (knob (ID::grnHaunt, "Haunt", Colours::grains));
    grn->add (knob (ID::grnRev, "Reverse", Colours::grains));
    grn->add (knob (ID::grnWidth, "Width", Colours::grains));
    grn->addHeaderToggle (st, ID::grnFreeze, "FREEZE");
    grn->addHeaderChoice (st, ID::grnHarm, 112);

    auto spc = std::make_unique<Panel> (st, "Abyss", Colours::space, ID::spcOn, 2);
    spc->add (knob (ID::spcAmt, "Amount", Colours::space));
    spc->add (knob (ID::spcDecay, "Decay", Colours::space));
    spc->add (knob (ID::spcDark, "Darkness", Colours::space));

    auto tone = std::make_unique<Panel> (st, "Tone", Colours::tone, ID::toneOn, 1);
    tone->add (knob (ID::toneLow, "Low cut", Colours::tone));
    tone->add (knob (ID::toneHigh, "High cut", Colours::tone));

    for (auto* pnl : { noise.get(), wob.get(), drv.get(), crs.get(), grn.get(), spc.get(), tone.get() })
        addAndMakeVisible (*pnl);
    panels.push_back (std::move (noise));
    panels.push_back (std::move (wob));
    panels.push_back (std::move (drv));
    panels.push_back (std::move (crs));
    panels.push_back (std::move (grn));
    panels.push_back (std::move (spc));
    panels.push_back (std::move (tone));

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presets.addItem (proc.getProgramName (i), i + 1);
    presets.onChange = [this] { const int i = presets.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) loadPreset (i); };
    prev.onClick = [this] { const int n = proc.getNumPrograms(); loadPreset ((proc.getCurrentProgram() + n - 1) % n); };
    next.onClick = [this] { loadPreset ((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); };
    for (auto* c : std::initializer_list<juce::Component*> { &presets, &prev, &next }) addAndMakeVisible (c);

    setSize (1040, 600);
    startTimerHz (30);
    timerCallback();
}

LumoraEditor::~LumoraEditor() { setLookAndFeel (nullptr); }

void LumoraEditor::loadPreset (int index)
{
    proc.setCurrentProgram (index);
    presets.setSelectedId (index + 1, juce::dontSendNotification);
    shownProgram = index;
}

void LumoraEditor::timerCallback()
{
    const float lvl = juce::jlimit (0.0f, 1.0f, proc.outputLevel.load() * 1.4f);
    glow = glow * 0.8f + lvl * 0.2f;
    vibe->slider.getProperties().set ("glow", glow);
    vibe->slider.repaint();
    for (auto& p : panels) p->refresh();
    if (shownProgram != proc.getCurrentProgram())
    {
        shownProgram = proc.getCurrentProgram();
        presets.setSelectedId (shownProgram + 1, juce::dontSendNotification);
    }
}

void LumoraEditor::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (Colours::bg1, 0, 0, Colours::bg2, 0, b.getHeight(), false));
    g.fillAll();
    // dusk: a dying red glow on the horizon, violet haze above, a pale moon
    g.setGradientFill (juce::ColourGradient (Colours::drive.withAlpha (0.22f), b.getCentreX(), b.getHeight() + 60, Colours::drive.withAlpha (0.0f), b.getCentreX(), b.getHeight() - 260, true));
    g.fillRect (b);
    g.setGradientFill (juce::ColourGradient (Colours::grains.withAlpha (0.12f), b.getWidth() - 160, 30, Colours::grains.withAlpha (0.0f), b.getWidth() - 560, 420, true));
    g.fillRect (b);
    g.setGradientFill (juce::ColourGradient (Colours::tone.withAlpha (0.10f), 215, 35, Colours::tone.withAlpha (0.0f), 215, 75, true));
    g.fillEllipse (175, -5, 80, 80);
    g.setColour (Colours::tone.withAlpha (0.85f));
    g.fillEllipse (204, 24, 22, 22);
    g.setColour (Colours::bg1.withAlpha (0.9f));
    g.fillEllipse (210, 21, 22, 22);   // crescent

    g.setGradientFill (juce::ColourGradient (Colours::tone, 24, 0, Colours::grains, 200, 0, false));
    g.setFont (font (32.0f, true));
    g.drawText ("LUMORA", 24, 14, 220, 40, juce::Justification::centredLeft);
    g.setColour (Colours::dim);
    g.setFont (font (13.0f));
    g.drawText ("darkness + clouds", 238, 26, 140, 20, juce::Justification::centredLeft);
    g.drawText ("Preset", 430, 22, 60, 24, juce::Justification::centredRight);
    g.drawText ("Drop it on any melody. Let the night in.", 20, getHeight() - 34, 220, 20, juce::Justification::centred);
}

void LumoraEditor::resized()
{
    presets.setBounds (500, 18, 260, 32);
    prev.setBounds (766, 18, 32, 32);
    next.setBounds (802, 18, 32, 32);

    vibe->setBounds (20, 84, 220, 250);
    mix->setBounds (24, 352, 104, 118);
    out->setBounds (132, 352, 104, 118);

    const int x0 = 258, y0 = 74, gap = 12;
    const int cw = (getWidth() - x0 - 20 - gap * 3) / 4;
    const int h1 = 214, h2 = getHeight() - y0 - h1 - gap - 18;
    for (int i = 0; i < 4; ++i)
        panels[(size_t) i]->setBounds (x0 + i * (cw + gap), y0, cw, h1);
    const int y1 = y0 + h1 + gap;
    panels[4]->setBounds (x0, y1, cw * 2 + gap, h2);
    panels[5]->setBounds (x0 + 2 * (cw + gap), y1, cw, h2);
    panels[6]->setBounds (x0 + 3 * (cw + gap), y1, cw, h2);
}
