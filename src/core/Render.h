#pragma once

#include <QImage>
#include <QVector>

#include "core/Annotation.h"
#include "core/Selection.h"

namespace fp {

// Renders the selected region at full native resolution, with annotations
// drawn as vectors. Pixels outside free-form shapes become transparent.
QImage renderSelection(const QImage &screen, qreal imageScale, const Selection &selection,
                       const QVector<Annotation> &annotations);

} // namespace fp
