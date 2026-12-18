#pragma once

class QAbstractSpinBox;

/** Ignora la rotella sugli spin finche' non hanno focus (anti-cambio accidentale). */
void installSpinBoxWheelGuard(QAbstractSpinBox* spin);
