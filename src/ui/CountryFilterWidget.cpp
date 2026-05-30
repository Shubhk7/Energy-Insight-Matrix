#include "ui/CountryFilterWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QFont>
#include <QApplication>
#include <QScreen>

// ─────────────────────────────────────────────────────────────────────────────
// Continent lookup — data-driven from all CSV Entity values
// ─────────────────────────────────────────────────────────────────────────────
static const QMap<QString, QString>& continentMap()
{
    static QMap<QString, QString> m;
    if (!m.isEmpty()) return m;

    // ── Africa ──────────────────────────────────────────────────────────────
    for (const QString& c : QStringList{
        "Algeria","Angola","Benin","Botswana","Burkina Faso","Burundi",
        "Cameroon","Cape Verde","Central African Republic","Chad","Comoros",
        "Congo","Cote d'Ivoire","Democratic Republic of Congo","Djibouti",
        "Egypt","Equatorial Guinea","Eritrea","Eswatini","Ethiopia",
        "Gabon","Gambia","Ghana","Guinea","Guinea-Bissau","Kenya",
        "Lesotho","Liberia","Libya","Madagascar","Malawi","Mali",
        "Mauritania","Mauritius","Morocco","Mozambique","Namibia","Niger",
        "Nigeria","Reunion","Rwanda","Saint Helena","Sao Tome and Principe",
        "Senegal","Seychelles","Sierra Leone","Somalia","South Africa",
        "South Sudan","Sudan","Tanzania","Togo","Tunisia","Uganda",
        "Western Sahara","Zambia","Zimbabwe",
        // regional aggregates classified here
        "Africa","Africa (EI)","Africa (Ember)",
        "Eastern Africa (EI)","Middle Africa (EI)","Northern Africa and Western Asia (UN SDG)",
        "Other Africa (EI)","Other Eastern Africa (EI)","Other Middle Africa (EI)",
        "Other Northern Africa (EI)","Other Southern Africa (EI)","Other Western Africa (EI)",
        "Sub-Saharan Africa (UN SDG)","Sub-Saharan Africa (WB)","Western Africa (EI)"
        }) m[c] = "Africa";

    // ── Asia ────────────────────────────────────────────────────────────────
    for (const QString& c : QStringList{
        "Afghanistan","Armenia","Azerbaijan","Bahrain","Bangladesh","Bhutan",
        "Brunei","Cambodia","China","Cyprus","East Timor","Georgia",
        "Hong Kong","India","Indonesia","Iran","Iraq","Israel","Japan",
        "Jordan","Kazakhstan","Kuwait","Kyrgyzstan","Laos","Lebanon",
        "Macao","Malaysia","Maldives","Mongolia","Myanmar","Nepal",
        "North Korea","Oman","Pakistan","Palestine","Philippines","Qatar",
        "Saudi Arabia","Singapore","South Korea","Sri Lanka","Syria",
        "Taiwan","Tajikistan","Thailand","Turkey","Turkmenistan",
        "United Arab Emirates","Uzbekistan","Vietnam","Yemen",
        // aggregates
        "Asia","Asia (Ember)","Asia (excl. China and India)","Asia Pacific (EI)",
        "ASEAN (Ember)","CIS (EI)","Central and Southern Asia (UN SDG)",
        "East Asia and Pacific (WB)","Eastern and South-Eastern Asia (UN SDG)",
        "Middle East (EI)","Middle East (Ember)",
        "Middle East, North Africa, Afghanistan and Pakistan (WB)",
        "Other Asia Pacific (EI)","Other CIS (EI)","Other Middle East (EI)",
        "South Asia (WB)","USSR"
        }) m[c] = "Asia";

    // ── Europe ──────────────────────────────────────────────────────────────
    for (const QString& c : QStringList{
        "Albania","Andorra","Austria","Belarus","Belgium","Bosnia and Herzegovina",
        "Bulgaria","Croatia","Czechia","Czechoslovakia","Denmark","East Germany",
        "Estonia","Faroe Islands","Finland","France","Germany","Gibraltar",
        "Greece","Greenland","Hungary","Iceland","Ireland","Italy","Kosovo",
        "Latvia","Liechtenstein","Lithuania","Luxembourg","Malta","Moldova",
        "Monaco","Montenegro","Netherlands","Netherlands Antilles","North Macedonia",
        "Norway","Poland","Portugal","Romania","Russia","Serbia",
        "Serbia and Montenegro","Slovakia","Slovenia","Spain","Sweden",
        "Switzerland","Ukraine","United Kingdom","West Germany","Yugoslavia",
        // aggregates
        "Europe","Europe (EI)","Europe (Ember)","Europe (UN)",
        "Europe (excl. EU-27)","Europe (excl. EU-28)",
        "Europe and Central Asia (WB)","Europe and Northern America (UN SDG)",
        "European Union (27)","European Union (28)","EU (Ember)",
        "Other Europe (EI)"
        }) m[c] = "Europe";

    // ── North America ───────────────────────────────────────────────────────
    for (const QString& c : QStringList{
        "Anguilla","Antigua and Barbuda","Aruba","Bahamas","Barbados","Belize",
        "Bermuda","Bonaire Sint Eustatius and Saba","British Virgin Islands",
        "Canada","Cayman Islands","Costa Rica","Cuba","Curacao","Dominica",
        "Dominican Republic","El Salvador","Greenland","Grenada","Guadeloupe",
        "Guatemala","Haiti","Honduras","Jamaica","Martinique","Mexico",
        "Montserrat","Nicaragua","Northern Mariana Islands","Panama",
        "Puerto Rico","Saint Kitts and Nevis","Saint Lucia",
        "Saint Pierre and Miquelon","Saint Vincent and the Grenadines",
        "Sint Maarten (Dutch part)","Trinidad and Tobago",
        "Turks and Caicos Islands","United States","United States Virgin Islands",
        // aggregates
        "Central America (EI)","North America","North America (EI)",
        "North America (Ember)","North America (WB)","North America (excl. USA)",
        "Northern America (UN)","Other Caribbean (EI)","Other North America (EI)"
        }) m[c] = "North America";

    // ── South America ───────────────────────────────────────────────────────
    for (const QString& c : QStringList{
        "Argentina","Bolivia","Brazil","Chile","Colombia","Ecuador",
        "Falkland Islands","French Guiana","Guyana","Paraguay","Peru",
        "Suriname","Uruguay","Venezuela",
        // aggregates
        "Latin America and Caribbean (Ember)","Latin America and Caribbean (WB)",
        "Latin America and the Caribbean (UN SDG)","Latin America and the Caribbean (UN)",
        "Other South America (EI)","Other South and Central America (EI)",
        "South America","South and Central America (EI)"
        }) m[c] = "South America";

    // ── Oceania ─────────────────────────────────────────────────────────────
    for (const QString& c : QStringList{
        "American Samoa","Australia","Cook Islands","Fiji","French Polynesia",
        "Guam","Kiribati","Marshall Islands","Micronesia (country)","Nauru",
        "New Caledonia","New Zealand","Niue","Palau","Papua New Guinea",
        "Samoa","Solomon Islands","Tonga","Tuvalu","Vanuatu",
        "Wallis and Futuna",
        // aggregates
        "Australia and New Zealand (UN SDG)","Oceania","Oceania (Ember)",
        "Oceania (UN SDG)","Oceania (UN)"
        }) m[c] = "Oceania";

    return m;
}

QString CountryFilterWidget::continentForCountry(const QString& country) const
{
    return continentMap().value(country, "Aggregates / Other");
}

// ─────────────────────────────────────────────────────────────────────────────
// Constructor / UI
// ─────────────────────────────────────────────────────────────────────────────
CountryFilterWidget::CountryFilterWidget(QWidget* parent)
    : QWidget(parent)
    , m_dark(true)
{
    buildUI();
    applyTheme(true);
}

void CountryFilterWidget::buildUI()
{
    QHBoxLayout* lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);

    // ── Pill button ──────────────────────────────────────────────────────────
    m_pillBtn = new QPushButton("🌍  All Countries  ▾", this);
    m_pillBtn->setObjectName("cfPill");
    m_pillBtn->setCheckable(true);
    m_pillBtn->setFixedHeight(32);
    m_pillBtn->setCursor(Qt::PointingHandCursor);
    m_pillBtn->setToolTip("Filter charts by country/region");
    connect(m_pillBtn, &QPushButton::clicked, this, &CountryFilterWidget::onPillClicked);
    lay->addWidget(m_pillBtn);

    // ── Floating popup ───────────────────────────────────────────────────────
    m_popup = new QFrame(nullptr, Qt::Popup | Qt::FramelessWindowHint);
    m_popup->setObjectName("cfPopup");
    m_popup->setMinimumWidth(300);
    m_popup->setMaximumWidth(340);
    m_popup->hide();

    QVBoxLayout* pv = new QVBoxLayout(m_popup);
    pv->setContentsMargins(10, 10, 10, 10);
    pv->setSpacing(6);

    // Search
    m_searchBox = new QLineEdit(m_popup);
    m_searchBox->setObjectName("cfSearch");
    m_searchBox->setPlaceholderText("Search countries…");
    m_searchBox->setFixedHeight(28);
    m_searchBox->setClearButtonEnabled(true);
    connect(m_searchBox, &QLineEdit::textChanged, this, &CountryFilterWidget::onSearchChanged);

    // All / None row
    QFrame* btnFrame = new QFrame(m_popup);
    QHBoxLayout* bh = new QHBoxLayout(btnFrame);
    bh->setContentsMargins(0, 0, 0, 0);
    bh->setSpacing(4);

    m_selectAllBtn = new QPushButton("All", btnFrame);
    m_selectAllBtn->setObjectName("cfSelectAll");
    m_selectAllBtn->setFixedHeight(22);
    m_selectAllBtn->setCursor(Qt::PointingHandCursor);
    connect(m_selectAllBtn, &QPushButton::clicked, this, &CountryFilterWidget::onSelectAllClicked);

    m_clearBtn = new QPushButton("None", btnFrame);
    m_clearBtn->setObjectName("cfClear");
    m_clearBtn->setFixedHeight(22);
    m_clearBtn->setCursor(Qt::PointingHandCursor);
    connect(m_clearBtn, &QPushButton::clicked, this, &CountryFilterWidget::onClearClicked);

    m_countLabel = new QLabel("All countries", btnFrame);
    m_countLabel->setObjectName("cfCount");
    QFont cf; cf.setPointSize(7); m_countLabel->setFont(cf);

    bh->addWidget(m_selectAllBtn);
    bh->addWidget(m_clearBtn);
    bh->addStretch();
    bh->addWidget(m_countLabel);

    // Tree
    m_treeWidget = new QTreeWidget(m_popup);
    m_treeWidget->setObjectName("cfList");
    m_treeWidget->setFixedHeight(300);
    m_treeWidget->setHeaderHidden(true);
    m_treeWidget->setColumnCount(1);
    m_treeWidget->setIndentation(16);
    m_treeWidget->setAnimated(false);
    connect(m_treeWidget, &QTreeWidget::itemChanged,
        this, &CountryFilterWidget::onItemChanged);

    pv->addWidget(m_searchBox);
    pv->addWidget(btnFrame);
    pv->addWidget(m_treeWidget);
}

// ─────────────────────────────────────────────────────────────────────────────
// setCountries — build 3-level tree: World → Continent → Country
// ─────────────────────────────────────────────────────────────────────────────
void CountryFilterWidget::setCountries(const QStringList& countries)
{
    m_allCountries = countries;
    m_blocking = true;
    m_treeWidget->clear();
    m_continentItems.clear();

    // Continent display order + emoji
    static const QStringList continentOrder = {
        "Africa", "Asia", "Europe",
        "North America", "South America", "Oceania", "Aggregates / Other"
    };
    static const QMap<QString, QString> continentEmoji = {
        {"Africa",            "🌍 Africa"},
        {"Asia",              "🌏 Asia"},
        {"Europe",            "🌍 Europe"},
        {"North America",     "🌎 North America"},
        {"South America",     "🌎 South America"},
        {"Oceania",           "🌏 Oceania"},
        {"Aggregates / Other","🌐 Aggregates / Other"}
    };

    // ── World root ───────────────────────────────────────────────────────────
    m_worldItem = new QTreeWidgetItem(m_treeWidget);
    m_worldItem->setText(0, "🌐 World (Global Data)");
    m_worldItem->setCheckState(0, Qt::Unchecked);
    m_worldItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
    QFont wf = m_worldItem->font(0);
    wf.setBold(true);
    wf.setPointSize(9);
    m_worldItem->setFont(0, wf);
    m_treeWidget->expandItem(m_worldItem);

    // ── Continent nodes ──────────────────────────────────────────────────────
    for (const QString& cont : continentOrder) {
        QTreeWidgetItem* ci = new QTreeWidgetItem(m_worldItem);
        ci->setText(0, continentEmoji.value(cont, cont));
        ci->setData(0, Qt::UserRole, cont);           // store plain continent name
        ci->setCheckState(0, Qt::Unchecked);
        ci->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsAutoTristate);
        QFont cf = ci->font(0);
        cf.setBold(true);
        cf.setPointSize(8);
        ci->setFont(0, cf);
        m_continentItems[cont] = ci;
        m_treeWidget->expandItem(ci);
    }

    // ── Country leaves ───────────────────────────────────────────────────────
    for (const QString& country : countries) {
        QString cont = continentForCountry(country);
        QTreeWidgetItem* parent = m_continentItems.value(cont, m_continentItems["Aggregates / Other"]);
        QTreeWidgetItem* item = new QTreeWidgetItem(parent);
        item->setText(0, country);
        item->setCheckState(0, Qt::Unchecked);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
    }

    m_treeWidget->expandItem(m_worldItem);
    for (auto* ci : m_continentItems)
        m_treeWidget->expandItem(ci);

    m_blocking = false;
    m_countLabel->setText("All countries");
    updatePillLabel();
}

// ─────────────────────────────────────────────────────────────────────────────
// selectedCountries — returns only leaf (country) level checked items
// ─────────────────────────────────────────────────────────────────────────────
QStringList CountryFilterWidget::selectedCountries() const
{
    QStringList sel;
    if (!m_worldItem) return sel;
    for (int ci = 0; ci < m_worldItem->childCount(); ++ci) {
        QTreeWidgetItem* cont = m_worldItem->child(ci);
        for (int li = 0; li < cont->childCount(); ++li) {
            QTreeWidgetItem* leaf = cont->child(li);
            if (leaf->checkState(0) == Qt::Checked && !leaf->isHidden())
                sel.append(leaf->text(0));
        }
    }
    return sel;
}

bool CountryFilterWidget::hasFilter() const { return !selectedCountries().isEmpty(); }

// ─────────────────────────────────────────────────────────────────────────────
// Item changed — cascade check states up (Qt::ItemIsAutoTristate handles down)
// ─────────────────────────────────────────────────────────────────────────────
void CountryFilterWidget::onItemChanged(QTreeWidgetItem* item, int /*column*/)
{
    if (m_blocking) return;
    m_blocking = true;

    // If a continent was clicked, cascade to all its visible children
    if (item != m_worldItem && item->parent() == m_worldItem) {
        Qt::CheckState state = item->checkState(0);
        if (state != Qt::PartiallyChecked) {
            for (int i = 0; i < item->childCount(); ++i) {
                QTreeWidgetItem* child = item->child(i);
                if (!child->isHidden())
                    child->setCheckState(0, state);
            }
        }
    }
    // If World was clicked, cascade to all continents and countries
    else if (item == m_worldItem) {
        Qt::CheckState state = item->checkState(0);
        if (state != Qt::PartiallyChecked) {
            for (int ci = 0; ci < m_worldItem->childCount(); ++ci) {
                QTreeWidgetItem* cont = m_worldItem->child(ci);
                cont->setCheckState(0, state);
                for (int li = 0; li < cont->childCount(); ++li) {
                    QTreeWidgetItem* leaf = cont->child(li);
                    if (!leaf->isHidden())
                        leaf->setCheckState(0, state);
                }
            }
        }
    }
    // If a leaf changed, update continent and world
    else {
        updateParentState(item);
    }

    m_blocking = false;

    QStringList sel = selectedCountries();
    m_countLabel->setText(sel.isEmpty() ? "All countries" : QString::number(sel.size()) + " selected");
    updatePillLabel();
    emit filterChanged(sel);
}

void CountryFilterWidget::updateParentState(QTreeWidgetItem* child)
{
    QTreeWidgetItem* cont = child->parent();
    if (!cont) return;

    int total = 0, checked = 0, partial = 0;
    for (int i = 0; i < cont->childCount(); ++i) {
        QTreeWidgetItem* leaf = cont->child(i);
        if (leaf->isHidden()) continue;
        ++total;
        if (leaf->checkState(0) == Qt::Checked) ++checked;
        else if (leaf->checkState(0) == Qt::PartiallyChecked) ++partial;
    }
    Qt::CheckState cs = (checked == total && total > 0) ? Qt::Checked
        : (checked > 0 || partial > 0) ? Qt::PartiallyChecked
        : Qt::Unchecked;
    cont->setCheckState(0, cs);

    // Update world
    if (!m_worldItem) return;
    int wTotal = 0, wChecked = 0, wPartial = 0;
    for (int ci = 0; ci < m_worldItem->childCount(); ++ci) {
        QTreeWidgetItem* c = m_worldItem->child(ci);
        ++wTotal;
        auto s = c->checkState(0);
        if (s == Qt::Checked) ++wChecked;
        else if (s == Qt::PartiallyChecked) ++wPartial;
    }
    Qt::CheckState ws = (wChecked == wTotal && wTotal > 0) ? Qt::Checked
        : (wChecked > 0 || wPartial > 0) ? Qt::PartiallyChecked
        : Qt::Unchecked;
    m_worldItem->setCheckState(0, ws);
}

// ─────────────────────────────────────────────────────────────────────────────
// Search
// ─────────────────────────────────────────────────────────────────────────────
void CountryFilterWidget::onSearchChanged(const QString& text)
{
    QString lower = text.toLower();
    if (!m_worldItem) return;

    for (int ci = 0; ci < m_worldItem->childCount(); ++ci) {
        QTreeWidgetItem* cont = m_worldItem->child(ci);
        bool anyVisible = false;
        for (int li = 0; li < cont->childCount(); ++li) {
            QTreeWidgetItem* leaf = cont->child(li);
            bool match = text.isEmpty() || leaf->text(0).toLower().contains(lower);
            leaf->setHidden(!match);
            if (match) anyVisible = true;
        }
        cont->setHidden(!text.isEmpty() && !anyVisible);
        if (anyVisible && !text.isEmpty())
            m_treeWidget->expandItem(cont);
        else if (text.isEmpty())
            m_treeWidget->expandItem(cont);
    }
    m_worldItem->setHidden(false);
}

// ─────────────────────────────────────────────────────────────────────────────
// Select All / Clear
// ─────────────────────────────────────────────────────────────────────────────
void CountryFilterWidget::onSelectAllClicked()
{
    if (!m_worldItem) return;
    m_blocking = true;
    for (int ci = 0; ci < m_worldItem->childCount(); ++ci) {
        QTreeWidgetItem* cont = m_worldItem->child(ci);
        for (int li = 0; li < cont->childCount(); ++li) {
            QTreeWidgetItem* leaf = cont->child(li);
            if (!leaf->isHidden()) leaf->setCheckState(0, Qt::Checked);
        }
        // update continent state
        cont->setCheckState(0, Qt::Checked);
    }
    m_worldItem->setCheckState(0, Qt::Checked);
    m_blocking = false;

    QStringList sel = selectedCountries();
    m_countLabel->setText(sel.isEmpty() ? "All countries" : QString::number(sel.size()) + " selected");
    updatePillLabel();
    emit filterChanged(sel);
}

void CountryFilterWidget::onClearClicked()
{
    if (!m_worldItem) return;
    m_blocking = true;
    for (int ci = 0; ci < m_worldItem->childCount(); ++ci) {
        QTreeWidgetItem* cont = m_worldItem->child(ci);
        for (int li = 0; li < cont->childCount(); ++li)
            cont->child(li)->setCheckState(0, Qt::Unchecked);
        cont->setCheckState(0, Qt::Unchecked);
    }
    m_worldItem->setCheckState(0, Qt::Unchecked);
    m_blocking = false;

    m_countLabel->setText("All countries");
    updatePillLabel();
    emit filterChanged({});
}

// ─────────────────────────────────────────────────────────────────────────────
// Popup / pill
// ─────────────────────────────────────────────────────────────────────────────
void CountryFilterWidget::onPillClicked()
{
    if (m_popup->isVisible()) {
        m_popup->hide();
        m_pillBtn->setChecked(false);
    }
    else {
        positionPopup();
        m_popup->show();
        m_popup->raise();
        m_pillBtn->setChecked(true);
        m_searchBox->setFocus();
    }
}

void CountryFilterWidget::positionPopup()
{
    QPoint globalPos = m_pillBtn->mapToGlobal(QPoint(0, m_pillBtn->height() + 2));
    m_popup->move(globalPos);
}

void CountryFilterWidget::updatePillLabel()
{
    QStringList sel = selectedCountries();
    if (sel.isEmpty())
        m_pillBtn->setText("🌍  All Countries  ▾");
    else if (sel.size() == 1)
        m_pillBtn->setText("🌍  " + sel.first() + "  ▾");
    else
        m_pillBtn->setText("🌍  " + QString::number(sel.size()) + " Countries  ▾");
}

// ─────────────────────────────────────────────────────────────────────────────
// Theme
// ─────────────────────────────────────────────────────────────────────────────
void CountryFilterWidget::applyTheme(bool dark)
{
    m_dark = dark;
    setStyleSheet(buildStyleSheet(dark));
    m_popup->setStyleSheet(buildPopupStyleSheet(dark));
}

QString CountryFilterWidget::buildStyleSheet(bool dark) const
{
    if (dark) {
        return R"(
            QPushButton#cfPill {
                background-color: #1e2535; color: #94a3b8;
                border: 1px solid #2c3448; border-radius: 6px;
                padding: 0 14px; font-size: 9pt;
                text-align: left;
            }
            QPushButton#cfPill:hover   { background-color: #252e44; color: #c8d0e0; }
            QPushButton#cfPill:checked { background-color: #2c3448; color: #e8eef8;
                                         border-color: #3d4f6b; }
        )";
    }
    else {
        return R"(
            QPushButton#cfPill {
                background-color: #f1f5f9; color: #475569;
                border: 1px solid #cbd5e1; border-radius: 6px;
                padding: 0 14px; font-size: 9pt;
                text-align: left;
            }
            QPushButton#cfPill:hover   { background-color: #e2e8f0; }
            QPushButton#cfPill:checked { background-color: #e2e8f0; border-color: #94a3b8; }
        )";
    }
}

QString CountryFilterWidget::buildPopupStyleSheet(bool dark) const
{
    if (dark) {
        return R"(
            QFrame#cfPopup {
                background-color: #1a2030; border: 1px solid #2c3448;
                border-radius: 8px;
            }
            QLineEdit#cfSearch {
                background-color: #1e2535; color: #c8d0e0;
                border: 1px solid #2c3448; border-radius: 5px;
                padding: 0 8px; font-size: 8pt;
            }
            QTreeWidget#cfList {
                background-color: #131720; color: #94a3b8;
                border: 1px solid #1e2535; border-radius: 5px; font-size: 8pt;
            }
            QTreeWidget#cfList::item { padding: 3px 6px; }
            QTreeWidget#cfList::item:hover { background-color: #1e2535; }
            QTreeWidget#cfList::item:selected { background-color: #1e2535; }
            QPushButton#cfSelectAll, QPushButton#cfClear {
                background-color: #1e2535; color: #64748b;
                border: 1px solid #2c3448; border-radius: 4px;
                padding: 0 8px; font-size: 7pt;
            }
            QPushButton#cfSelectAll:hover, QPushButton#cfClear:hover {
                background-color: #252e44; color: #94a3b8;
            }
            QLabel#cfCount { color: #374151; font-size: 7pt; }
        )";
    }
    else {
        return R"(
            QFrame#cfPopup {
                background-color: #ffffff; border: 1px solid #cbd5e1;
                border-radius: 8px;
            }
            QLineEdit#cfSearch {
                background-color: #f1f5f9; color: #1e293b;
                border: 1px solid #cbd5e1; border-radius: 5px;
                padding: 0 8px; font-size: 8pt;
            }
            QTreeWidget#cfList {
                background-color: #ffffff; color: #1e293b;
                border: 1px solid #e2e8f0; border-radius: 5px; font-size: 8pt;
            }
            QTreeWidget#cfList::item { padding: 3px 6px; }
            QTreeWidget#cfList::item:hover { background-color: #f1f5f9; }
            QTreeWidget#cfList::item:selected { background-color: #f1f5f9; }
            QPushButton#cfSelectAll, QPushButton#cfClear {
                background-color: #f1f5f9; color: #64748b;
                border: 1px solid #cbd5e1; border-radius: 4px;
                padding: 0 8px; font-size: 7pt;
            }
            QPushButton#cfSelectAll:hover, QPushButton#cfClear:hover { background-color: #e2e8f0; }
            QLabel#cfCount { color: #94a3b8; font-size: 7pt; }
        )";
    }
}