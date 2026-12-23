#pragma once

// The interface between the program and its plugins. The program knows only
// this header. Each plugin is a separate shared library that implements it.

#include <QString>
#include <QtPlugin>

class TextFilterInterface {
public:
    virtual ~TextFilterInterface() = default;

    virtual QString name() const = 0;
    virtual QString apply(const QString& text) const = 0;
};

#define TextFilterInterface_iid "org.tutorial.lesson13.TextFilterInterface/1.0"
Q_DECLARE_INTERFACE(TextFilterInterface, TextFilterInterface_iid)
