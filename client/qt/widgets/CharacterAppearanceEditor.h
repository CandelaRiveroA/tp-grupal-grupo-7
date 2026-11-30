#pragma once

#include <QObject>
#include <QString>
#include <cstdint>
#include <map>

#include "common/model/draft/CharacterAppearance.h"
#include "qt/util/CharacterLayers.h"

class CharacterLayerSource;
class CharacterPreview;
class CycleRow;
class LobbyAssets;
class QWidget;
class SliderRow;

// Edita la apariencia del personaje: retrato, filas de ciclo y sliders.
// Arma sus dos columnas al construirse; la pantalla decide dónde va cada una.
class CharacterAppearanceEditor: public QObject {
    Q_OBJECT

public:
    CharacterAppearanceEditor(const CharacterLayerSource& source, const LobbyAssets& assets,
                              QWidget* parent);

    // Columnas de controles (hijas de parent); la pantalla las coloca en su ventana.
    QWidget* previewColumn() const;
    QWidget* sliderColumn() const;

    const CharacterAppearance& appearance() const;
    void setAppearance(const CharacterAppearance& newAppearance);

signals:
    void appearanceChanged();

private:
    QWidget* makePreviewColumn(QWidget* parent);
    QWidget* makeSliderColumn(QWidget* parent);
    QWidget* makeRow(CharacterLayer layer, const QString& name, QWidget* parent);
    QWidget* makeSlider(CharacterLayer layer, const QString& name, const QString& objectName,
                        QWidget* parent);
    void cycleLayer(CharacterLayer layer, int direction);
    void setLayer(CharacterLayer layer, std::uint8_t index);
    void applyAppearance();

    const CharacterLayerSource& source_;
    const LobbyAssets& assets_;
    CharacterLayers layers_;
    CharacterPreview* preview_ = nullptr;
    std::map<CharacterLayer, CycleRow*> cycleRows_;
    std::map<CharacterLayer, SliderRow*> sliderRows_;
    QWidget* previewColumn_ = nullptr;
    QWidget* sliderColumn_ = nullptr;
    CharacterAppearance appearance_;
};
