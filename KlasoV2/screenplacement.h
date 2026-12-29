#ifndef SCREENPLACEMENT_H
#define SCREENPLACEMENT_H

#include <QGuiApplication>
#include <QRect>
#include <QScreen>
#include <QSize>
#include <QWidget>

// Dónde y de qué tamaño aparece una pantalla cuando se llega a ella desde otra.
//
// Cada pantalla conserva su propio tamaño (el menú principal está diseñado a
// 1231x857; el inicio de sesión, a 800x700), se centra sobre la pantalla de la
// que se viene y nunca se sale del área útil del monitor (sin la barra de menús
// ni el Dock). Si el monitor es más pequeño que el diseño, la ventana se
// encoge hasta caber en lugar de quedar con la barra de título fuera de la
// pantalla.
//
// Todo es "header only" para poder probarlo desde los tests sin enlazar nada más.
namespace ScreenPlacement {

// Tamaño del área de trabajo de una ventana que, con su marco (barra de
// título y bordes: `frameExtra`), cabe en `available`.
inline QSize fittedClientSize(const QSize &wanted, const QSize &frameExtra, const QRect &available)
{
    return wanted.boundedTo(available.size() - frameExtra);
}

// Marco que queda centrado sobre `anchorFrame` y dentro de `available`.
inline QRect placedFrame(const QRect &anchorFrame, const QSize &frameSize, const QRect &available)
{
    QRect frame(QPoint(0, 0), frameSize);
    frame.moveCenter(anchorFrame.center());
    // qMax(..., izquierda) al final: si el marco no cupiera, gana el borde izquierdo/superior
    // (la barra de título nunca queda fuera de la pantalla).
    const int x = qMax(available.left(), qMin(frame.left(), available.right() + 1 - frame.width()));
    const int y = qMax(available.top(), qMin(frame.top(), available.bottom() + 1 - frame.height()));
    frame.moveTopLeft(QPoint(x, y));
    return frame;
}

// Coloca `to` (todavía oculta) con su propio tamaño, centrada sobre `from`
// y dentro de `available`.
inline void placeOver(const QWidget &from, QWidget &to, const QRect &available)
{
    to.winId(); // crea la ventana nativa: así el marco ya tiene su tamaño real
    const QSize extra = to.frameGeometry().size() - to.size();
    to.resize(fittedClientSize(to.size(), extra, available));
    to.move(placedFrame(from.frameGeometry(), to.frameGeometry().size(), available).topLeft());
}

// Igual, con el área útil del monitor donde está `from`.
inline void placeOver(const QWidget &from, QWidget &to)
{
    const QScreen *screen = from.screen() ? from.screen() : QGuiApplication::primaryScreen();
    placeOver(from, to, screen->availableGeometry());
}

} // namespace ScreenPlacement

#endif // SCREENPLACEMENT_H
