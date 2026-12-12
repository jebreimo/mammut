#include "TransformPanel.h"

namespace {

// A slider that extends its range when a value outside it is typed in.
class ExtendingSlider : public juce::Slider {
public:
    double getValueFromText(const juce::String& text) override
    {
        double value = text.getDoubleValue();
        if (value < getMinimum())
            setRange(value, getMaximum(), getInterval());
        else if (value > getMaximum())
            setRange(getMinimum(), value, getInterval());
        return value;
    }
};

}

class TransformPanel::Section : public juce::Component {
public:
    Section(const mammut::TransformInfo& info, bool showGroup, ApplyFn applyFn)
        : transform(info), apply(std::move(applyFn)), group({}, info.name)
    {
        if (showGroup)
            addAndMakeVisible(group);
        group.setColour(juce::GroupComponent::outlineColourId, juce::Colour(0xb0000000));

        for (const auto& param : transform.parameters) {
            if (param.type == mammut::ParameterType::Boolean) {
                auto toggle = std::make_unique<juce::ToggleButton>(param.label);
                addAndMakeVisible(*toggle);
                toggles.push_back(std::move(toggle));
                sliders.push_back(nullptr);
                labels.push_back(nullptr);
            } else {
                auto label = std::make_unique<juce::Label>(juce::String(), param.label);
                label->setFont(juce::FontOptions(14.0f));
                addAndMakeVisible(*label);

                auto slider = std::make_unique<ExtendingSlider>();
                slider->setSliderStyle(juce::Slider::LinearHorizontal);
                slider->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 80, 20);
                slider->setRange(param.minimum, param.maximum,
                                 param.type == mammut::ParameterType::Integer ? 1.0 : 0.0);
                if (param.type == mammut::ParameterType::Real)
                    slider->setNumDecimalPlacesToDisplay(param.maximum - param.minimum > 100 ? 1 : 3);
                slider->setColour(juce::Slider::thumbColourId, juce::Colour(0x75fffcfc));
                slider->setColour(juce::Slider::trackColourId, juce::Colour(0x7f000000));
                slider->setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xffe6c76b));
                addAndMakeVisible(*slider);

                labels.push_back(std::move(label));
                sliders.push_back(std::move(slider));
                toggles.push_back(nullptr);
            }
        }

        description.setText(transform.description, juce::dontSendNotification);
        description.setFont(juce::FontOptions(12.0f));
        description.setJustificationType(juce::Justification::topLeft);
        description.setMinimumHorizontalScale(1.0f);
        description.setTooltip(transform.description);
        addAndMakeVisible(description);

        doIt.setButtonText("Do it!");
        doIt.setColour(juce::TextButton::buttonColourId, juce::Colour(0x957f7f9f));
        doIt.onClick = [this] { this->apply(this->transform, values(), false); };
        addAndMakeVisible(doIt);

        redoIt.setButtonText("Redo it!");
        redoIt.setTooltip("Same as pressing Undo and then \"Do it!\"");
        redoIt.setColour(juce::TextButton::buttonColourId, juce::Colour(0x957f7f9f));
        redoIt.onClick = [this] { this->apply(this->transform, values(), true); };
        if (!transform.writes_files)
            addAndMakeVisible(redoIt);

        reset.setButtonText("reset");
        reset.setColour(juce::TextButton::buttonColourId, juce::Colour(0x3b7d7dab));
        reset.onClick = [this] { resetValues(); };
        if (!transform.parameters.empty())
            addAndMakeVisible(reset);

        resetValues();
    }

    mammut::ParameterValues values() const
    {
        mammut::ParameterValues v;
        for (size_t i = 0; i < transform.parameters.size(); ++i)
            v.push_back(sliders[i] ? sliders[i]->getValue() : (toggles[i]->getToggleState() ? 1.0 : 0.0));
        return v;
    }

    void resetValues()
    {
        for (size_t i = 0; i < transform.parameters.size(); ++i) {
            const auto& p = transform.parameters[i];
            if (sliders[i]) {
                sliders[i]->setRange(p.minimum, p.maximum, sliders[i]->getInterval());
                sliders[i]->setValue(p.default_value, juce::dontSendNotification);
            } else {
                toggles[i]->setToggleState(p.default_value > 0.5, juce::dontSendNotification);
            }
        }
    }

    void resized() override
    {
        auto area = getLocalBounds();
        group.setBounds(area);
        area = area.reduced(8).withTrimmedTop(6);

        // Buttons on the right, description below them or below the parameters.
        auto buttons = area.removeFromRight(std::min(220, area.getWidth() / 3));
        auto buttonRow = buttons.removeFromTop(32);
        const int buttonCount = 1 + (redoIt.isVisible() ? 1 : 0) + (reset.isVisible() ? 1 : 0);
        const int buttonWidth = buttonRow.getWidth() / buttonCount;
        doIt.setBounds(buttonRow.removeFromLeft(buttonWidth).reduced(2));
        if (redoIt.isVisible())
            redoIt.setBounds(buttonRow.removeFromLeft(buttonWidth).reduced(2));
        if (reset.isVisible())
            reset.setBounds(buttonRow.reduced(2));

        const int rowHeight = 28;
        for (size_t i = 0; i < transform.parameters.size(); ++i) {
            auto row = area.removeFromTop(rowHeight).reduced(0, 2);
            if (sliders[i]) {
                labels[i]->setBounds(row.removeFromLeft(std::min(170, row.getWidth() / 3)));
                sliders[i]->setBounds(row);
            } else {
                toggles[i]->setBounds(row.withTrimmedLeft(std::min(170, row.getWidth() / 3)));
            }
        }

        if (area.getHeight() >= 28)
            description.setBounds(area.withTrimmedLeft(4));
        else
            description.setBounds(buttons.withTrimmedTop(4));
    }

private:
    const mammut::TransformInfo& transform;
    ApplyFn apply;
    juce::GroupComponent group;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::ToggleButton>> toggles;
    juce::Label description;
    juce::TextButton doIt, redoIt, reset;
};

TransformPanel::TransformPanel(const juce::String& title,
                               std::vector<const mammut::TransformInfo*> transforms, ApplyFn apply)
    : group({}, title)
{
    const bool multiple = transforms.size() > 1;
    group.setColour(juce::GroupComponent::outlineColourId, juce::Colour(0xb0000000));
    addAndMakeVisible(group);
    for (const auto* t : transforms) {
        sections.push_back(std::make_unique<Section>(*t, multiple, apply));
        addAndMakeVisible(*sections.back());
    }
}

TransformPanel::~TransformPanel() = default;

void TransformPanel::resized()
{
    auto area = getLocalBounds().reduced(4, 0).withTrimmedBottom(4);
    group.setBounds(area);
    if (sections.size() == 1) {
        sections.front()->setBounds(area);
        return;
    }
    auto inner = area.reduced(8).withTrimmedTop(6);
    const int width = inner.getWidth() / static_cast<int>(sections.size());
    for (auto& section : sections)
        section->setBounds(inner.removeFromLeft(width).reduced(4, 0));
}

ZoomPanel::ZoomPanel() : group({}, "Zoom")
{
    group.setColour(juce::GroupComponent::outlineColourId, juce::Colour(0xb0000000));
    addAndMakeVisible(group);

    zoomToggle.onClick = [this] {
        if (onZoom)
            onZoom(zoomToggle.getToggleState());
    };
    addAndMakeVisible(zoomToggle);

    leftButton.setConnectedEdges(juce::Button::ConnectedOnRight);
    leftButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0x7bb46b1f));
    leftButton.onClick = [this] {
        if (onLeft)
            onLeft();
    };
    addAndMakeVisible(leftButton);

    rightButton.setConnectedEdges(juce::Button::ConnectedOnLeft);
    rightButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0x8fab6e38));
    rightButton.onClick = [this] {
        if (onRight)
            onRight();
    };
    addAndMakeVisible(rightButton);
}

void ZoomPanel::setZoomed(bool zoomed)
{
    zoomToggle.setToggleState(zoomed, juce::dontSendNotification);
}

void ZoomPanel::resized()
{
    auto area = getLocalBounds().reduced(4, 0).withTrimmedBottom(4);
    group.setBounds(area);
    area = area.reduced(12).withTrimmedTop(4);
    zoomToggle.setBounds(area.removeFromLeft(80));
    area.removeFromLeft(8);
    leftButton.setBounds(area.removeFromLeft(area.getWidth() / 2));
    rightButton.setBounds(area);
}
