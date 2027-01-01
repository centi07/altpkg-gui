#pragma once

#include <QSplitter>

// Only a space between the two sides. Some styles fill a wide handle with a color.
class Splitter : public QSplitter
{
public:
    Splitter() { setHandleWidth(12); }

protected:
    QSplitterHandle *createHandle() override
    {
        struct Handle : QSplitterHandle {
            using QSplitterHandle::QSplitterHandle;
            void paintEvent(QPaintEvent *) override {}
        };
        return new Handle(orientation(), this);
    }
};
