// Interface du plugin, reprise de « Fuzz Seeker » (maquette de Guillaume), sans la colonne Split.
//
//   ┌──────────────┬─────────────────────────────┐
//   │ Fuzz         │ Seeker                      │  titre + interrupteur
//   ├──────────────┼──────────────┬──────────────┤
//   │ Gain         │ Nombre de pas│ Résonance    │
//   │ Tonalité     │ Tempo        │ Fréq. basse  │
//   ├──────────────┤ Subdivision  │ Fréq. haute  │
//   │ Blend        ├──────────────┴──────────────┤
//   │ Niveau       │ Blend        │ Niveau       │
//   └──────────────┴──────────────┴──────────────┘
//
// La télécommande (docs/seeker/) a la même interface et le même potentiomètre (docs/seeker/potentiometre.svg).
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>
#include "BinaryData.h"

namespace seekerui {

// ---- Charte ----
const juce::Colour kBackground { 0xff2e2e2e };
const juce::Colour kLine       { 0xffffffff };
const juce::Colour kText       { 0xffffffff };
const juce::Colour kLedOff     { 0xff4a4a4a };
const juce::Colour kLedOn      { 0xfff0ff32 };

inline juce::Font uiFont(float size, bool bold = false) {
    return juce::Font(juce::FontOptions("Helvetica", size, bold ? juce::Font::bold : juce::Font::plain));
}

// ---- Dessin des potentiomètres (SVG) et des interrupteurs (cercles) ----
class PedalLookAndFeel : public juce::LookAndFeel_V4 {
public:
    PedalLookAndFeel() {
        knob = juce::Drawable::createFromSVGString(
            juce::String::fromUTF8(BinaryData::potentiometre_svg, BinaryData::potentiometre_svgSize));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                          float startAngle, float endAngle, juce::Slider&) override {
        if (knob == nullptr) return;
        const float size  = (float) juce::jmin(w, h);
        const float cx    = (float) x + (float) w * 0.5f;
        const float cy    = (float) y + (float) h * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const auto  b     = knob->getDrawableBounds();
        const float scale = size / juce::jmax(b.getWidth(), b.getHeight());
        // centre du SVG → origine, mise à l'échelle, rotation, puis au centre du bouton
        const auto t = juce::AffineTransform::translation(-b.getCentreX(), -b.getCentreY())
                           .scaled(scale)
                           .rotated(angle)
                           .translated(cx, cy);
        knob->draw(g, 1.0f, t);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) override {
        const float d = 15.0f;
        const auto  r = b.getLocalBounds().toFloat();
        g.setColour(b.getToggleState() ? kLedOn : kLedOff);
        g.fillEllipse(r.getCentreX() - d * 0.5f, r.getCentreY() - d * 0.5f, d, d);
    }

private:
    std::unique_ptr<juce::Drawable> knob;
};

// ---- Un paramètre : titre, potentiomètre, valeur + unité ----
class KnobGroup : public juce::Component {
public:
    using Formatter = std::function<juce::String(float)>;

    static constexpr int kKnob   = 72;
    static constexpr int kLabelH = 24;
    static constexpr int kGap    = 8;
    static constexpr int kHeight = kLabelH + kGap + kKnob + kGap + kLabelH;

    KnobGroup(juce::AudioProcessorValueTreeState& state, const juce::String& paramId,
              const juce::String& title, Formatter fmt)
        : format(std::move(fmt)) {
        titleLabel.setText(title, juce::dontSendNotification);
        for (auto* l : { &titleLabel, &valueLabel }) {
            l->setFont(uiFont(19.0f));
            l->setJustificationType(juce::Justification::centred);
            l->setColour(juce::Label::textColourId, kText);
            l->setInterceptsMouseClicks(false, false);
            addAndMakeVisible(*l);
        }

        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters(juce::MathConstants<float>::twoPi - 2.5f,
                                   juce::MathConstants<float>::twoPi + 2.5f, true);
        addAndMakeVisible(slider);

        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(state, paramId, slider);
        if (auto* p = state.getParameter(paramId))   // double-clic : valeur par défaut
            slider.setDoubleClickReturnValue(true, p->convertFrom0to1(p->getDefaultValue()));

        slider.onValueChange = [this] { updateValue(); };
        updateValue();
    }

    void resized() override {
        auto r = getLocalBounds();
        titleLabel.setBounds(r.removeFromTop(kLabelH));
        valueLabel.setBounds(r.removeFromBottom(kLabelH));
        slider.setBounds(r.withSizeKeepingCentre(kKnob, kKnob));
    }

private:
    void updateValue() { valueLabel.setText(format((float) slider.getValue()), juce::dontSendNotification); }

    Formatter format;
    juce::Label titleLabel, valueLabel;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ---- Titre de colonne + interrupteur on/off ----
class ColumnHeader : public juce::Component {
public:
    ColumnHeader(juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& title) {
        label.setText(title, juce::dontSendNotification);
        label.setFont(uiFont(22.0f, true));
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, kText);
        addAndMakeVisible(label);
        button.setClickingTogglesState(true);
        addAndMakeVisible(button);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, paramId, button);
    }

    void resized() override {
        auto r = getLocalBounds();
        label.setBounds(r.removeFromTop(48).withTrimmedTop(14));
        button.setBounds(r.withSizeKeepingCentre(28, 28).withY(r.getY() + 2));
    }

private:
    juce::Label label;
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

// ---- Formats d'affichage des valeurs ----
namespace fmt {
inline juce::String number(float v, int decimals) {
    return decimals == 0 ? juce::String(juce::roundToInt(v)) : juce::String(v, decimals);
}
inline KnobGroup::Formatter unit(const juce::String& u, int decimals = 0) {
    return [u, decimals](float v) { return number(v, decimals) + " " + u; };
}
inline KnobGroup::Formatter percent() {
    return [](float v) { return juce::String(juce::roundToInt(v)) + " %"; };
}
inline KnobGroup::Formatter hertz() {
    return [](float v) {
        return v >= 1000.0f ? juce::String(v / 1000.0f, 1) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz";
    };
}
inline KnobGroup::Formatter decibels() {             // en dixièmes de dB, comme sur la pédale
    return [](float v) {
        const int t = juce::roundToInt(v);
        return number((float) t / 10.0f, t % 10 == 0 ? 0 : 1) + " dB";
    };
}
inline KnobGroup::Formatter plain(int decimals) {
    return [decimals](float v) { return number(v, decimals); };
}
inline KnobGroup::Formatter choice(juce::StringArray items) {
    return [items](float v) { return items[juce::jlimit(0, items.size() - 1, juce::roundToInt(v))]; };
}
} // namespace fmt

// ---- Le panneau, dessiné à sa taille de référence (100 %) ----
class SeekerPanel : public juce::Component {
public:
    // Géométrie (px)
    static constexpr int kMargin  = 32;
    static constexpr int kColW    = 225;              // Fuzz ; Seeker = 2 × kColW
    static constexpr int kTitleH  = 96;
    static constexpr int kRowH    = 170;
    static constexpr int kRows    = 4;
    static constexpr int kWidth   = kMargin * 2 + kColW * 3;
    static constexpr int kHeight  = kMargin * 2 + kTitleH + kRowH * kRows;

    explicit SeekerPanel(juce::AudioProcessorValueTreeState& s) : state(s) {
        setLookAndFeel(&lnf);

        // En-têtes
        headers.push_back(std::make_unique<ColumnHeader>(state, "FUZZ",   "Fuzz"));
        headers.push_back(std::make_unique<ColumnHeader>(state, "SEEKER", "Seeker"));
        for (auto& h : headers) addAndMakeVisible(*h);

        // Colonne 1 : Fuzz
        add("FGAIN",  "Gain",                             fmt::unit("dB"),  0, 0);
        add("FTONE",  juce::String::fromUTF8("Tonalité"), fmt::hertz(),     0, 1);
        add("FMIX",   "Blend",                            fmt::percent(),   0, 2);
        add("FLEVEL", "Niveau",                           fmt::decibels(),  0, 3);

        // Colonnes 2 et 3 : Seeker, à gauche le rythme, à droite les fréquences
        add("STEPS",  "Nombre de pas", fmt::plain(0),    1, 0);
        add("BPM",    "Tempo",         fmt::unit("BPM"), 1, 1);
        add("SUBDIV", "Subdivision",
            fmt::choice({ "Noires", "Croches", "Triolets", "Doubles-croches" }), 1, 2);
        add("RESO",   juce::String::fromUTF8("Résonance"),   fmt::percent(), 2, 0);
        add("MINHZ",  juce::String::fromUTF8("Fréq. basse"), fmt::hertz(),   2, 1);
        add("MAXHZ",  juce::String::fromUTF8("Fréq. haute"), fmt::hertz(),   2, 2);
        add("MIX",    "Blend",  fmt::percent(),  1, 3);
        add("LEVEL",  "Niveau", fmt::decibels(), 2, 3);

        setSize(kWidth, kHeight);
    }

    ~SeekerPanel() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override {
        g.fillAll(kBackground);
        g.setColour(kLine);
        // filets de 1 px à l'écran, quelle que soit la taille de la fenêtre
        const float t = 1.0f / juce::jmax(0.1f, getTransform().mat00);

        const float x0 = (float) kMargin, y0 = (float) kMargin;
        const float x1 = (float) (kWidth - kMargin), y1 = (float) (kHeight - kMargin);
        const float yTitle = y0 + (float) kTitleH;
        const float xSeeker = x0 + (float) kColW;

        g.drawRect(juce::Rectangle<float>(x0, y0, x1 - x0, y1 - y0), t);   // cadre
        g.drawLine(x0, yTitle, x1, yTitle, t);                             // sous les titres
        g.drawLine(xSeeker, y0, xSeeker, y1, t);                           // entre les colonnes
        g.drawLine(x0, rowTop(2), xSeeker, rowTop(2), t);                 // Fuzz : groupe 1 | groupe 2
        g.drawLine(xSeeker, rowTop(3), x1, rowTop(3), t);                 // Seeker : groupe 1 | groupe 2
    }

    void resized() override {
        // en-têtes : Fuzz, Seeker (double largeur)
        const int widths[2] = { kColW, 2 * kColW };
        int x = kMargin;
        for (size_t i = 0; i < headers.size(); ++i) {
            headers[i]->setBounds(x, kMargin, widths[i], kTitleH);
            x += widths[i];
        }
        // paramètres : sous-colonne (0..2) × ligne (0..3)
        for (auto& k : knobs) {
            const int cx = kMargin + k.col * kColW;
            const int y  = (int) rowTop(k.row) + (kRowH - KnobGroup::kHeight) / 2;
            k.comp->setBounds(cx + 8, y, kColW - 16, KnobGroup::kHeight);
        }
    }

private:
    struct Placed { std::unique_ptr<KnobGroup> comp; int col; int row; };

    float rowTop(int row) const { return (float) (kMargin + kTitleH + row * kRowH); }

    void add(const juce::String& id, const juce::String& title, KnobGroup::Formatter f, int col, int row) {
        auto k = std::make_unique<KnobGroup>(state, id, title, std::move(f));
        addAndMakeVisible(*k);
        knobs.push_back({ std::move(k), col, row });
    }

    juce::AudioProcessorValueTreeState& state;
    PedalLookAndFeel lnf;
    std::vector<std::unique_ptr<ColumnHeader>> headers;
    std::vector<Placed> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SeekerPanel)
};

// ---- La fenêtre du plugin : le panneau mis à l'échelle ----
// Ouvre à 70 % de la taille de référence ; redimensionnable de 50 à 150 %,
// proportions conservées (coin en bas à droite).
class SeekerEditor : public juce::AudioProcessorEditor {
public:
    static constexpr float kDefaultScale = 0.7f;
    static constexpr float kMinScale     = 0.5f;
    static constexpr float kMaxScale     = 1.5f;

    SeekerEditor(juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s)
        : AudioProcessorEditor(p), panel(s) {
        addAndMakeVisible(panel);
        const float w = (float) SeekerPanel::kWidth, h = (float) SeekerPanel::kHeight;
        setResizable(true, true);
        setResizeLimits(juce::roundToInt(w * kMinScale), juce::roundToInt(h * kMinScale),
                        juce::roundToInt(w * kMaxScale), juce::roundToInt(h * kMaxScale));
        if (auto* c = getConstrainer())
            c->setFixedAspectRatio((double) w / (double) h);
        setSize(juce::roundToInt(w * kDefaultScale), juce::roundToInt(h * kDefaultScale));
    }

    void paint(juce::Graphics& g) override { g.fillAll(kBackground); }

    void resized() override {
        const float scale = (float) getWidth() / (float) SeekerPanel::kWidth;
        panel.setBounds(0, 0, SeekerPanel::kWidth, SeekerPanel::kHeight);
        panel.setTransform(juce::AffineTransform::scale(scale));
    }

private:
    SeekerPanel panel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SeekerEditor)
};

} // namespace seekerui

using seekerui::SeekerEditor;
