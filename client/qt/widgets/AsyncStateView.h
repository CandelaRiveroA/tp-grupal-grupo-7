#pragma once

#include <map>
#include <vector>

class QWidget;

// Estado de una pantalla que espera datos de un servicio asíncrono.
enum class ScreenState {
    Loading,
    Ready,
    Empty,
    Error,
};

// Muestra solo los widgets registrados para el estado actual; no es dueño de ninguno.
// Un widget puede atender varios estados (el mismo status sirve para carga, vacío y error).
class AsyncStateView {
public:
    AsyncStateView();

    // Registra un widget visible en ese estado (un estado puede tener varios o ninguno).
    void bind(ScreenState state, QWidget* widget);
    void setState(ScreenState state) const;

private:
    // Clave por widget y no por estado: un mismo widget atiende a varios estados.
    std::map<QWidget*, std::vector<ScreenState>> bindings_;
};
