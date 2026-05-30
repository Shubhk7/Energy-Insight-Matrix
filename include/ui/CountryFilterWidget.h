#pragma once

#include <QWidget>
#include <QStringList>
#include <QMap>
#include <QSet>

class QLineEdit;
class QTreeWidget;
class QTreeWidgetItem;
class QPushButton;
class QLabel;
class QFrame;

// ─────────────────────────────────────────────────────────────────────────────
// CountryFilterWidget
//
// A compact pill-button. Clicking it toggles a floating popup panel
// containing a searchable 3-level tree: World → Continent → Country.
// All nodes are expanded by default. Cascading tri-state checkboxes.
// ─────────────────────────────────────────────────────────────────────────────
class CountryFilterWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CountryFilterWidget(QWidget* parent = nullptr);

    void setCountries(const QStringList& countries);
    QStringList selectedCountries() const;   // empty = all
    bool hasFilter() const;
    void applyTheme(bool dark);

signals:
    void filterChanged(QStringList selected);

private slots:
    void onPillClicked();
    void onSearchChanged(const QString& text);
    void onSelectAllClicked();
    void onClearClicked();
    void onItemChanged(QTreeWidgetItem* item, int column);

private:
    void buildUI();
    void positionPopup();
    void updatePillLabel();
    void updateParentState(QTreeWidgetItem* child);
    void updateWorldState();
    QString continentForCountry(const QString& country) const;
    QString buildStyleSheet(bool dark) const;
    QString buildPopupStyleSheet(bool dark) const;

    // Pill button (always visible)
    QPushButton* m_pillBtn = nullptr;

    // Floating popup
    QFrame* m_popup = nullptr;
    QLineEdit* m_searchBox = nullptr;
    QTreeWidget* m_treeWidget = nullptr;
    QPushButton* m_selectAllBtn = nullptr;
    QPushButton* m_clearBtn = nullptr;
    QLabel* m_countLabel = nullptr;

    // Tree structure
    QTreeWidgetItem* m_worldItem = nullptr;
    QMap<QString, QTreeWidgetItem*> m_continentItems;

    QStringList m_allCountries;
    bool        m_dark = true;
    bool        m_blocking = false;
};