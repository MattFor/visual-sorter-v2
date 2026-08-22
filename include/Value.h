//
// Created by MattFor on 31.03.2025.
//

#ifndef VALUE_H
#define VALUE_H

// For later files
#include <vector>

/**
 * One bar of the visualisation: the number being sorted plus the x offset the
 * bar is drawn at. Sorting moves whole Value objects around, so the x offsets
 * are recomputed from the element index every frame rather than swapped along.
 */
class Value
{
    float m_x;     // The x-position where the bar starts being drawn
    float m_value; // The value to be sorted (height of the bar)

public:
    // Constructors
    Value() : m_x(0.0f), m_value(0.0f)
    {}

    Value(const int value, const float x) : m_x(x), m_value(static_cast<float>(value))
    {}

    Value(const float value, const float x) : m_x(x), m_value(value)
    {}

    // Getters
    [[nodiscard]] float getX() const;

    [[nodiscard]] float getValue() const
    {
        return m_value;
    }

    // Setters
    void setX(float x);
    void setValue(float value);
};

#endif // VALUE_H
