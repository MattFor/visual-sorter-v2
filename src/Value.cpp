//
// Created by MattFor on 31.03.2025.
//

#include "../include/Value.h"

// Getters
float Value::getX() const
{
    return m_x;
}

// Setters
void Value::setValue(const float value)
{
    m_value = value;
}

void Value::setX(const float x)
{
    m_x = x;
}
