// Copyright (c) 2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <qt/digidollarreceivewidget.h>

#include <base58.h>
#include <chainparams.h>
#include <interfaces/wallet.h>
#include <key_io.h>
#include <qt/walletmodel.h>
#include <qt/clientmodel.h>
#include <qt/guiutil.h>
#include <qt/qrimagewidget.h>
#include <qt/sendcoinsrecipient.h>
#include <qt/recentrequeststablemodel.h>
#include <qt/digidollarreceiverequest.h>
#include <consensus/amount.h>
#include <digidollar/paymentlink.h>
#include <streams.h>
#include <util/strencodings.h>
#include <util/string.h>
#include <wallet/types.h>

#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QDateTime>
#include <QLocale>
#include <QStandardPaths>
#include <QMenu>
#include <QAction>
#include <QCursor>
#include <QDialog>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QSettings>
#include <QSignalBlocker>

#include <set>

Q_DECLARE_METATYPE(RecentRequestEntry)

namespace {
constexpr auto DISPLAY_CENTS = "DigiDollar/DisplayCents";
constexpr int REQUEST_ROLE = Qt::UserRole + 2;

bool ParseDigiDollarRequestAmount(const QString& text, bool cents, CAmount& amount)
{
    amount = 0;
    if (text.isEmpty()) return true;
    if (!cents) {
        const auto parsed = DigiDollar::ParsePaymentAmount(text.toStdString());
        if (!parsed) return false;
        amount = *parsed;
        return true;
    }
    const auto parsed = DigiDollar::ParseDDAmount(text.toStdString(), DigiDollar::DDAmountUnit::CENTS,
                                                  DigiDollar::MAX_DD_RPC_AMOUNT_CENTS);
    if (!parsed.ok() || !DigiDollar::IsPaymentAmount(parsed.cents)) return false;
    amount = parsed.cents;
    return true;
}

QString FormatRequestAmount(CAmount amount, bool cents)
{
    return cents ? QString::number(amount) : QString::fromStdString(DigiDollar::FormatDDAmountDollars(amount));
}

bool IsCurrentNetworkDigiDollarAddress(const QString& address)
{
    return CDigiDollarAddress::IsValidDigiDollarAddressForCurrentNetwork(address.toStdString());
}
} // namespace

DigiDollarReceiveWidget::DigiDollarReceiveWidget(QWidget *parent) :
    QWidget(parent),
    m_contextMenu(nullptr),
    m_mainLayout(nullptr),
    m_generateFrame(nullptr),
    m_generateLayout(nullptr),
    m_labelLabel(nullptr),
    m_labelEdit(nullptr),
    m_amountLabel(nullptr),
    m_amountEdit(nullptr),
    m_amountUnit(nullptr),
    m_messageLabel(nullptr),
    m_messageEdit(nullptr),
    m_generateButton(nullptr),
    m_clearButton(nullptr),
    m_qrFrame(nullptr),
    m_qrLayout(nullptr),
    m_emptyStateLabel(nullptr),
    m_qrTitle(nullptr),
    m_qrImage(nullptr),
    m_addressEdit(nullptr),
    m_qrButtonLayout(nullptr),
    m_copyAddressButton(nullptr),
    m_copyLinkButton(nullptr),
    m_copyQRButton(nullptr),
    m_saveQRButton(nullptr),
    m_requestsFrame(nullptr),
    m_requestsLayout(nullptr),
    m_requestsTitle(nullptr),
    m_requestsTable(nullptr),
    m_requestsButtonLayout(nullptr),
    m_showRequestButton(nullptr),
    m_editRequestButton(nullptr),
    m_removeRequestButton(nullptr),
    m_noRequestsLabel(nullptr),
    m_walletModel(nullptr),
    m_clientModel(nullptr)
{
    setupUI();
    connectSignals();
    // applyTheme(); // REMOVED: Now handled by CSS files
}

DigiDollarReceiveWidget::~DigiDollarReceiveWidget()
{
    // Qt will handle cleanup of child widgets
}

void DigiDollarReceiveWidget::setupUI()
{
    // Create main layout - compact like DGB tabs
    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setSpacing(0);
    m_mainLayout->setContentsMargins(0, 0, 0, 0);

    // Setup sections
    setupGenerateSection();
    setupQRSection();
    setupRecentRequestsSection();

    // Give the requests section stretch priority to expand and fill available space
    // No addStretch() at end - let the table section grow instead

    setLayout(m_mainLayout);
}

void DigiDollarReceiveWidget::setupGenerateSection()
{
    // Create generate frame
    m_generateFrame = new QFrame(this);
    m_generateFrame->setFrameStyle(QFrame::StyledPanel);
    m_generateFrame->setFrameShadow(QFrame::Sunken);
    m_generateFrame->setObjectName("generateFrame");

    m_generateLayout = new QGridLayout(m_generateFrame);
    m_generateLayout->setSpacing(4);
    m_generateLayout->setContentsMargins(6, 6, 6, 6);

    // Label field (optional)
    m_labelLabel = new QLabel(tr("&Label:"), this);
    m_labelLabel->setObjectName("labelLabel");
    m_labelLabel->setToolTip(tr("Optional label to identify this request"));

    m_labelEdit = new QLineEdit(this);
    m_labelEdit->setObjectName("labelEdit");
    m_labelEdit->setPlaceholderText(tr("e.g., Invoice #123"));
    m_labelEdit->setToolTip(tr("An optional label to identify this payment request"));
    m_labelLabel->setBuddy(m_labelEdit);

    // Amount field (optional)
    m_amountLabel = new QLabel(tr("&Amount:"), this);
    m_amountLabel->setObjectName("amountLabel");
    m_amountLabel->setToolTip(tr("Optional amount in DigiDollar"));

    m_amountEdit = new QLineEdit(this);
    m_amountEdit->setObjectName("amountEdit");
    m_amountUnit = new QComboBox(this);
    m_amountUnit->setObjectName("ddReceiveUnit");
    m_amountUnit->setAccessibleName(tr("Amount unit"));
    m_amountUnit->addItems({QStringLiteral("$DD"), tr("DD cents")});
    m_amountUnit->setCurrentIndex(QSettings().value(DISPLAY_CENTS, false).toBool() ? 1 : 0);
    m_amountEdit->setPlaceholderText(displayCents() ? QStringLiteral("0") : QStringLiteral("0.00"));
    m_amountEdit->setToolTip(tr("Optional amount in the selected unit"));
    m_amountLabel->setBuddy(m_amountEdit);

    // Message field (optional)
    m_messageLabel = new QLabel(tr("&Message:"), this);
    m_messageLabel->setObjectName("messageLabel");
    m_messageLabel->setToolTip(tr("Optional message for the payment"));

    m_messageEdit = new QLineEdit(this);
    m_messageEdit->setObjectName("messageEdit");
    m_messageEdit->setPlaceholderText(tr("Payment for goods or services"));
    m_messageEdit->setToolTip(tr("An optional message to attach to the payment request"));
    m_messageLabel->setBuddy(m_messageEdit);

    // Buttons
    m_generateButton = new QPushButton(tr("&Generate New Address"), this);
    m_generateButton->setObjectName("generateButton");
    m_generateButton->setProperty("ddState", "primaryEnabled");
    m_generateButton->setToolTip(tr("Generate a new DigiDollar receiving address"));
    m_generateButton->setMinimumWidth(175);
    m_generateButton->setStyleSheet(
        "QPushButton#generateButton:enabled {"
        "  background-color: #16804f;"
        "  color: #ffffff;"
        "  border: 1px solid #16804f;"
        "  border-radius: 4px;"
        "  padding: 6px 12px;"
        "  font-weight: 600;"
        "}"
        "QPushButton#generateButton:enabled:hover {"
        "  background-color: #21a866;"
        "}"
        "QPushButton#generateButton:enabled:pressed {"
        "  background-color: #0b3f2a;"
        "}"
        "QPushButton#generateButton:disabled {"
        "  background-color: #d0d0d0;"
        "  color: #777777;"
        "  border: 1px solid #b8b8b8;"
        "  border-radius: 4px;"
        "  padding: 6px 12px;"
        "}");

    m_clearButton = new QPushButton(tr("C&lear"), this);
    m_clearButton->setObjectName("clearButton");
    m_clearButton->setToolTip(tr("Clear all input fields"));

    // Add to layout
    m_generateLayout->addWidget(m_labelLabel, 0, 0);
    m_generateLayout->addWidget(m_labelEdit, 0, 1, 1, 2);

    m_generateLayout->addWidget(m_amountLabel, 1, 0);
    auto* amountLayout = new QHBoxLayout();
    amountLayout->addWidget(m_amountEdit, 1);
    amountLayout->addWidget(m_amountUnit);
    auto* network = new QLabel(tr("Taproot (%1)").arg(QString::fromStdString(Params().GetChainTypeString())), this);
    network->setObjectName("ddAddressType");
    amountLayout->addWidget(network);
    m_generateLayout->addLayout(amountLayout, 1, 1, 1, 2);
    m_generateLayout->setColumnStretch(1, 1);

    m_generateLayout->addWidget(m_messageLabel, 2, 0);
    m_generateLayout->addWidget(m_messageEdit, 2, 1, 1, 2);

    QHBoxLayout* buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_clearButton);
    buttonLayout->addWidget(m_generateButton);

    m_generateLayout->addLayout(buttonLayout, 3, 0, 1, 3);

    m_mainLayout->addWidget(m_generateFrame);
}

void DigiDollarReceiveWidget::setupQRSection()
{
    // Create QR frame - compact design
    m_qrFrame = new QFrame(this);
    m_qrFrame->setFrameStyle(QFrame::StyledPanel);
    m_qrFrame->setFrameShadow(QFrame::Sunken);
    m_qrFrame->setObjectName("qrFrame");
    m_qrFrame->setVisible(false); // Hidden until address is generated

    m_qrLayout = new QVBoxLayout(m_qrFrame);
    m_qrLayout->setSpacing(4);
    m_qrLayout->setContentsMargins(8, 6, 8, 6);

    // Title - smaller font
    m_qrTitle = new QLabel(tr("Your DigiDollar Address"), this);
    m_qrTitle->setObjectName("qrTitle");
    QFont titleFont = m_qrTitle->font();
    titleFont.setPointSize(titleFont.pointSize() + 1);
    titleFont.setBold(true);
    m_qrTitle->setFont(titleFont);
    m_qrTitle->setAlignment(Qt::AlignCenter);

    // The full-size QR is displayed in the details dialog.
    m_qrImage = new QRImageWidget(this);
    m_qrImage->setObjectName("qrImage");
    m_qrImage->hide();

    // Address edit - compact
    m_addressEdit = new QLineEdit(this);
    m_addressEdit->setObjectName("addressEdit");
    m_addressEdit->setReadOnly(true);
    m_addressEdit->setFont(GUIUtil::fixedPitchFont());
    m_addressEdit->setAlignment(Qt::AlignCenter);
    m_addressEdit->setMinimumHeight(28);

    // Copy button inline with address
    m_qrButtonLayout = new QHBoxLayout();
    m_qrButtonLayout->setSpacing(8);
    m_qrButtonLayout->setContentsMargins(0, 0, 0, 0);

    m_copyAddressButton = new QPushButton(tr("Copy Address"), this);
    m_copyAddressButton->setObjectName("copyAddressButton");
    m_copyAddressButton->setToolTip(tr("Copy the DigiDollar address to the clipboard"));
    m_copyLinkButton = new QPushButton(tr("Copy Payment Link"), this);
    m_copyLinkButton->setObjectName("copyLinkButton");

    m_copyQRButton = new QPushButton(tr("Copy &QR Code"), this);
    m_copyQRButton->setObjectName("copyQRButton");
    m_copyQRButton->setToolTip(tr("Copy the QR code image to the clipboard"));

    m_saveQRButton = new QPushButton(tr("&Save QR Code"), this);
    m_saveQRButton->setObjectName("saveQRButton");
    m_saveQRButton->setToolTip(tr("Save the QR code as an image file"));

    m_qrButtonLayout->addStretch();
    m_qrButtonLayout->addWidget(m_copyAddressButton);
    m_qrButtonLayout->addWidget(m_copyLinkButton);
    m_qrButtonLayout->addWidget(m_copyQRButton);
    m_qrButtonLayout->addWidget(m_saveQRButton);
    m_qrButtonLayout->addStretch();

    // Add to layout - compact vertical arrangement
    m_qrLayout->addWidget(m_qrTitle);
    m_qrLayout->addWidget(m_addressEdit);
    m_qrLayout->addLayout(m_qrButtonLayout);

    m_mainLayout->addWidget(m_qrFrame);

    m_emptyStateLabel = new QLabel(tr("Generate a new DigiDollar address to receive $DD."), this);
    m_emptyStateLabel->setObjectName("emptyStateLabel");
    m_emptyStateLabel->setAlignment(Qt::AlignCenter);
    m_emptyStateLabel->setWordWrap(true);
    m_emptyStateLabel->setMinimumHeight(42);
    m_emptyStateLabel->setToolTip(tr("No receive address is shown until you generate or select a DigiDollar payment request."));
    m_mainLayout->addWidget(m_emptyStateLabel);

    // Frame starts hidden, shown when address is generated or selected.
}

void DigiDollarReceiveWidget::setupRecentRequestsSection()
{
    // Create requests frame
    m_requestsFrame = new QFrame(this);
    m_requestsFrame->setFrameStyle(QFrame::StyledPanel);
    m_requestsFrame->setFrameShadow(QFrame::Sunken);
    m_requestsFrame->setObjectName("requestsFrame");

    m_requestsLayout = new QVBoxLayout(m_requestsFrame);
    m_requestsLayout->setSpacing(4);
    m_requestsLayout->setContentsMargins(6, 6, 6, 6);

    // Title
    m_requestsTitle = new QLabel(tr("Recent Payment Requests"), this);
    m_requestsTitle->setObjectName("requestsTitle");
    QFont titleFont = m_requestsTitle->font();
    titleFont.setPointSize(titleFont.pointSize() + 1);
    titleFont.setBold(true);
    m_requestsTitle->setFont(titleFont);

    // Table with improved column configuration
    m_requestsTable = new QTableWidget(this);
    m_requestsTable->setObjectName("requestsTable");
    m_requestsTable->setColumnCount(5);
    m_requestsTable->setHorizontalHeaderLabels({tr("Date"), tr("Label"), tr("Amount"), tr("Address"), tr("Message")});
    m_requestsTable->horizontalHeader()->moveSection(4, 2);
    m_requestsTable->verticalHeader()->setVisible(false);
    m_requestsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_requestsTable->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_requestsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_requestsTable->setAlternatingRowColors(true);
    m_requestsTable->setShowGrid(false);
    // Removed setMinimumHeight - allow table to shrink with window
    m_requestsTable->setContextMenuPolicy(Qt::CustomContextMenu);
    m_requestsTable->setSortingEnabled(true);
    m_requestsTable->sortItems(0, Qt::DescendingOrder);

    // Let the date column fit the computer's regional format.
    m_requestsTable->setColumnWidth(1, 120);  // Label
    m_requestsTable->setColumnWidth(4, 170);  // Message
    m_requestsTable->horizontalHeader()->setStretchLastSection(true);  // Address fills remaining
    m_requestsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_requestsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_requestsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_requestsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);

    // No requests label (shown when table is empty)
    m_noRequestsLabel = new QLabel(tr("No recent payment requests"), this);
    m_noRequestsLabel->setObjectName("noRequestsLabel");
    m_noRequestsLabel->setAlignment(Qt::AlignCenter);
    // Removed setMinimumHeight - allow to shrink with window

    // Buttons
    m_requestsButtonLayout = new QHBoxLayout();

    m_showRequestButton = new QPushButton(tr("&Show"), this);
    m_showRequestButton->setObjectName("showRequestButton");
    m_showRequestButton->setToolTip(tr("Show the selected request"));
    m_showRequestButton->setEnabled(false);

    m_editRequestButton = new QPushButton(tr("&Edit"), this);
    m_editRequestButton->setObjectName("editRequestButton");
    m_editRequestButton->setToolTip(tr("Edit the selected request"));
    m_editRequestButton->setEnabled(false);

    m_removeRequestButton = new QPushButton(tr("&Remove"), this);
    m_removeRequestButton->setObjectName("removeRequestButton");
    m_removeRequestButton->setToolTip(tr("Remove the selected request from history"));
    m_removeRequestButton->setEnabled(false);

    m_requestsButtonLayout->addWidget(m_showRequestButton);
    m_requestsButtonLayout->addWidget(m_editRequestButton);
    m_requestsButtonLayout->addWidget(m_removeRequestButton);
    m_requestsButtonLayout->addStretch();

    // Add to layout
    m_requestsLayout->addWidget(m_requestsTitle);
    m_requestsLayout->addWidget(m_requestsTable, 1);  // Stretch factor 1 - table expands
    m_requestsLayout->addWidget(m_noRequestsLabel);
    m_requestsLayout->addLayout(m_requestsButtonLayout);

    // Initially show "no requests" label
    m_requestsTable->setVisible(false);
    m_noRequestsLabel->setVisible(true);

    // Add with stretch factor so this section expands to fill available space
    m_mainLayout->addWidget(m_requestsFrame, 1);
}

void DigiDollarReceiveWidget::connectSignals()
{
    // Generate section
    connect(m_generateButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onGenerateAddressClicked);
    connect(m_clearButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onClearClicked);
    connect(m_amountUnit, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &DigiDollarReceiveWidget::changeAmountUnit);

    // QR section
    connect(m_copyLinkButton, &QPushButton::clicked, this, &DigiDollarReceiveWidget::copyURI);
    connect(m_copyAddressButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onCopyAddressClicked);
    connect(m_copyQRButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onCopyQRClicked);
    connect(m_saveQRButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onSaveQRClicked);

    // Recent requests section
    connect(m_requestsTable, &QTableWidget::itemSelectionChanged,
            this, &DigiDollarReceiveWidget::onRecentRequestSelected);
    connect(m_showRequestButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onShowRequestClicked);
    connect(m_editRequestButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onEditRequestClicked);
    connect(m_removeRequestButton, &QPushButton::clicked,
            this, &DigiDollarReceiveWidget::onRemoveRequestClicked);
    connect(m_requestsTable, &QTableWidget::cellDoubleClicked,
            this, &DigiDollarReceiveWidget::onRecentRequestDoubleClicked);
    connect(m_requestsTable, &QWidget::customContextMenuRequested,
            this, &DigiDollarReceiveWidget::showContextMenu);

    // Create context menu
    m_contextMenu = new QMenu(this);
    m_contextMenu->addAction(tr("&Edit request"), this, &DigiDollarReceiveWidget::editRequest);
    m_contextMenu->addSeparator();
    m_contextMenu->addAction(tr("Copy Payment &Link"), this, &DigiDollarReceiveWidget::copyURI);
    m_contextMenu->addAction(tr("&Copy address"), this, &DigiDollarReceiveWidget::copyAddress);
    m_contextMenu->addAction(tr("Copy &label"), this, &DigiDollarReceiveWidget::copyLabel);
    m_contextMenu->addAction(tr("Copy &message"), this, &DigiDollarReceiveWidget::copyMessage);
    m_contextMenu->addAction(tr("Copy &amount"), this, &DigiDollarReceiveWidget::copyAmount);
}

void DigiDollarReceiveWidget::setWalletModel(WalletModel* model)
{
    if (model != m_walletModel) {
        clearFields();
        m_requestsTable->clearSelection();
    }
    m_walletModel = model;
    updateRecentRequests();
}

void DigiDollarReceiveWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    m_amountUnit->setCurrentIndex(QSettings().value(DISPLAY_CENTS, false).toBool() ? 1 : 0);
}

bool DigiDollarReceiveWidget::displayCents() const
{
    return m_amountUnit->currentIndex() == 1;
}

void DigiDollarReceiveWidget::changeAmountUnit(int index)
{
    const bool cents = index == 1;
    CAmount amount{0};
    if (!ParseDigiDollarRequestAmount(m_amountEdit->text(), !cents, amount)) {
        const QSignalBlocker blocker(m_amountUnit);
        m_amountUnit->setCurrentIndex(cents ? 0 : 1);
        Q_EMIT message(tr("Invalid Amount"), tr("Correct or clear the amount before changing units."), QMessageBox::Warning);
        return;
    }
    QSettings().setValue(DISPLAY_CENTS, cents);
    m_amountEdit->setPlaceholderText(cents ? QStringLiteral("0") : QStringLiteral("0.00"));
    if (amount) m_amountEdit->setText(FormatRequestAmount(amount, cents));
    updateRecentRequests();
}

void DigiDollarReceiveWidget::setClientModel(ClientModel* model)
{
    m_clientModel = model;

    if (m_clientModel) {
        // applyTheme(); // REMOVED: Now handled by CSS files
    }
}

void DigiDollarReceiveWidget::updateView()
{
    updateRecentRequests();
}

void DigiDollarReceiveWidget::updateRecentRequests()
{
    populateRecentRequests();
}

// REMOVED: applyTheme() - All styling now handled by CSS files (light.css/dark.css)
// This method was overriding the CSS theme with programmatic styling
void DigiDollarReceiveWidget::applyTheme()
{
    // Method disabled - CSS handles all theming now
}

void DigiDollarReceiveWidget::setMonospacedFont(bool use_embedded_font)
{
    if (use_embedded_font) {
        m_addressEdit->setFont(GUIUtil::fixedPitchFont());
    }
}

void DigiDollarReceiveWidget::onGenerateAddressClicked()
{
    if (!m_walletModel) {
        Q_EMIT message(tr("Error"), tr("No wallet model available"), QMessageBox::Critical);
        return;
    }

    generateNewAddress();
}

void DigiDollarReceiveWidget::generateNewAddress()
{
    if (!m_walletModel) {
        return;
    }

    SendCoinsRecipient recipient;
    if (!ParseDigiDollarRequestAmount(m_amountEdit->text(), displayCents(), recipient.amount)) {
        Q_EMIT message(tr("Invalid Amount"),
                       displayCents() ? tr("Enter 100 to 10,000,000 DD cents or leave the amount blank.")
                                      : tr("Enter 1.00 to 100,000.00 DD in whole cents, or leave the amount blank."),
                       QMessageBox::Warning);
        m_amountEdit->setFocus();
        return;
    }

    recipient.label = m_labelEdit->text();
    recipient.message = m_messageEdit->text();
    recipient.address = m_walletModel->getNewDigiDollarAddress(recipient.label.isEmpty() ? tr("Payment request") : recipient.label);
    if (recipient.address.isEmpty()) {
        Q_EMIT message(tr("Error"), tr("Failed to generate new DigiDollar address"), QMessageBox::Critical);
        return;
    }
    if (DigiDollarReceiveRequestDialog::paymentLink(recipient).isEmpty()) {
        Q_EMIT message(tr("Invalid payment link"), tr("Check the address or shorten the label and message."), QMessageBox::Warning);
        return;
    }
    auto* requests = m_walletModel->getRecentRequestsTableModel();
    const int64_t id = requests ? requests->addNewRequest(recipient) : 0;
    if (!id) {
        Q_EMIT message(tr("Error"), tr("The address was created, but the payment request could not be saved."), QMessageBox::Critical);
        return;
    }

    clearFields();
    updateRecentRequests();
    selectRequest(recipient.address, id);
    showRequest(selectedRow());
}

void DigiDollarReceiveWidget::onCopyAddressClicked()
{
    copyAddress();
}

void DigiDollarReceiveWidget::onCopyQRClicked()
{
    if (m_copyQRButton->isEnabled()) m_qrImage->copyImage();
}

void DigiDollarReceiveWidget::onSaveQRClicked()
{
    if (!m_saveQRButton->isEnabled()) {
        return;
    }

    QString defaultPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString defaultFileName = defaultPath + "/digidollar-" + m_addressEdit->text().left(8) + ".png";

    QString fileName = QFileDialog::getSaveFileName(this, tr("Save QR Code"),
                                                    defaultFileName, tr("PNG Image (*.png)"));
    if (fileName.isEmpty()) {
        return;
    }

    QImage qrImage = m_qrImage->exportImage();
    if (qrImage.save(fileName, "PNG")) {
        Q_EMIT message(tr("QR Code Saved"),
                      tr("QR code saved successfully to:\n%1").arg(fileName),
                      QMessageBox::Information);
    } else {
        Q_EMIT message(tr("Error"), tr("Failed to save QR code"), QMessageBox::Critical);
    }
}

void DigiDollarReceiveWidget::onClearClicked()
{
    clearFields();
    m_requestsTable->clearSelection();
}

void DigiDollarReceiveWidget::clearFields()
{
    m_labelEdit->clear();
    m_amountEdit->clear();
    m_messageEdit->clear();
}

void DigiDollarReceiveWidget::onRecentRequestSelected()
{
    const auto selection = m_requestsTable->selectionModel()->selectedRows();
    m_showRequestButton->setEnabled(!selection.isEmpty());
    m_editRequestButton->setEnabled(selection.size() == 1);
    m_removeRequestButton->setEnabled(!selection.isEmpty());
    m_qrFrame->setVisible(selection.size() == 1);
    m_emptyStateLabel->setVisible(selection.isEmpty());

    const int row = selection.size() == 1 ? selection.first().row() : -1;
    m_addressEdit->setText(addressFromRow(row));
    RecentRequestEntry entry;
    const bool saved = requestFromRow(row, entry);
    const auto link = saved ? DigiDollarReceiveRequestDialog::paymentLink(entry.recipient) : QString{};
    m_copyAddressButton->setEnabled(saved);
    m_copyLinkButton->setEnabled(!link.isEmpty());
    m_qrImage->clear();
    const bool qr = !link.isEmpty() && m_qrImage->setQR(link, entry.recipient.address, DigiDollar::MAX_PAYMENT_LINK_BYTES);
    m_copyQRButton->setEnabled(qr);
    m_saveQRButton->setEnabled(qr);
}

void DigiDollarReceiveWidget::onShowRequestClicked()
{
    for (const auto& index : m_requestsTable->selectionModel()->selectedRows()) {
        showRequest(index.row());
    }
}

void DigiDollarReceiveWidget::showRequest(int row)
{
    RecentRequestEntry entry;
    if (!requestFromRow(row, entry)) return;
    auto* dialog = new DigiDollarReceiveRequestDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setModel(m_walletModel);
    dialog->setInfo(entry.recipient);
    dialog->show();
}

void DigiDollarReceiveWidget::onRemoveRequestClicked()
{
    for (const auto& index : m_requestsTable->selectionModel()->selectedRows()) {
        RecentRequestEntry entry;
        if (!requestFromRow(index.row(), entry) ||
            !m_walletModel->wallet().setAddressReceiveRequest(DecodeDigiDollarAddress(entry.recipient.address.toStdString()), ToString(entry.id), "")) {
            Q_EMIT message(tr("Error"), tr("Could not remove all selected payment requests."), QMessageBox::Critical);
            break;
        }
    }
    updateRecentRequests();
}

void DigiDollarReceiveWidget::onEditRequestClicked()
{
    const int row = selectedRow();
    if (row < 0 || row >= m_requestsTable->rowCount()) {
        return;
    }
    editDigiDollarRequest(row);
}

void DigiDollarReceiveWidget::populateRecentRequests()
{
    // A wallet refresh or unit switch can change row order. Restore the exact
    // selected requests, including when several use the same address.
    std::set<std::pair<QString, int64_t>> selected;
    for (const auto& index : m_requestsTable->selectionModel()->selectedRows()) {
        RecentRequestEntry entry;
        if (requestFromRow(index.row(), entry)) selected.emplace(entry.recipient.address, entry.id);
    }

    QSignalBlocker blocker(m_requestsTable);
    m_requestsTable->setSortingEnabled(false);
    m_requestsTable->setRowCount(0);
    if (m_walletModel) {
        for (const auto& request : m_walletModel->wallet().getAddressReceiveRequests()) {
            DataStream stream{MakeUCharSpan(request)};
            RecentRequestEntry entry;
            try {
                stream >> entry;
            } catch (const std::exception&) {
                continue;
            }
            if (entry.id <= 0 || !IsCurrentNetworkDigiDollarAddress(entry.recipient.address)) continue;
            addRequestToTable(entry);
        }
    }
    m_requestsTable->setSortingEnabled(true);
    m_requestsTable->setVisible(m_requestsTable->rowCount() > 0);
    m_noRequestsLabel->setVisible(m_requestsTable->rowCount() == 0);
    if (!selected.empty()) {
        for (int i = 0; i < m_requestsTable->rowCount(); ++i) {
            auto* item = m_requestsTable->item(i, 3);
            if (selected.count({addressFromRow(i), item->data(Qt::UserRole + 1).toLongLong()})) {
                m_requestsTable->selectionModel()->select(m_requestsTable->model()->index(i, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
            }
        }
    }
    blocker.unblock();
    onRecentRequestSelected();
}

void DigiDollarReceiveWidget::addRequestToTable(const RecentRequestEntry& entry)
{
    const auto& date = entry.date;
    const auto& label = entry.recipient.label;
    const auto& address = entry.recipient.address;
    const auto& message = entry.recipient.message;
    const int row = m_requestsTable->rowCount();
    m_requestsTable->insertRow(row);

    // Date column
    auto* dateItem = new GUIUtil::NumericTableWidgetItem(QLocale::system().toString(date.date(), QLocale::ShortFormat));
    dateItem->setData(Qt::UserRole, date.toSecsSinceEpoch());
    dateItem->setToolTip(date.isValid() ? GUIUtil::dateTimeStr(date) : tr("No date"));
    m_requestsTable->setItem(row, 0, dateItem);

    // Label column
    QTableWidgetItem* labelItem = new QTableWidgetItem(label.isEmpty() ? tr("-") : label);
    labelItem->setToolTip(label.isEmpty() ? tr("No label") : label);
    m_requestsTable->setItem(row, 1, labelItem);

    // Amount column
    const QString amount = entry.recipient.amount == 0 ? tr("Any") :
        FormatRequestAmount(entry.recipient.amount, displayCents()) + QLatin1Char(' ') + m_amountUnit->currentText();
    auto* amountItem = new GUIUtil::NumericTableWidgetItem(amount);
    amountItem->setData(Qt::UserRole, static_cast<qlonglong>(entry.recipient.amount));
    amountItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_requestsTable->setItem(row, 2, amountItem);

    // Address column - store full address in UserRole for retrieval, show with tooltip
    QTableWidgetItem* addressItem = new QTableWidgetItem(address);
    addressItem->setData(Qt::UserRole, address);  // Store full address
    addressItem->setData(Qt::UserRole + 1, static_cast<qlonglong>(entry.id));
    addressItem->setData(REQUEST_ROLE, QVariant::fromValue(entry));
    addressItem->setToolTip(address.isEmpty() ? tr("No address available") : address);  // Show full address on hover
    addressItem->setFont(GUIUtil::fixedPitchFont());
    m_requestsTable->setItem(row, 3, addressItem);
    m_requestsTable->setItem(row, 4, new QTableWidgetItem(message.isEmpty() ? tr("-") : message));
}

void DigiDollarReceiveWidget::onRecentRequestDoubleClicked(int row, int column)
{
    Q_UNUSED(column);
    showRequest(row);
}

int DigiDollarReceiveWidget::selectedRow() const
{
    const auto rows = m_requestsTable->selectionModel()->selectedRows();
    return rows.size() == 1 ? rows.first().row() : -1;
}

void DigiDollarReceiveWidget::selectRequest(const QString& address, int64_t id)
{
    for (int i = 0; i < m_requestsTable->rowCount(); ++i) {
        if (addressFromRow(i) == address && m_requestsTable->item(i, 3)->data(Qt::UserRole + 1).toLongLong() == id) {
            m_requestsTable->setCurrentCell(i, 0, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            return;
        }
    }
}

QString DigiDollarReceiveWidget::addressFromRow(int row) const
{
    if (row < 0 || row >= m_requestsTable->rowCount()) {
        return {};
    }

    QTableWidgetItem* addressItem = m_requestsTable->item(row, 3); // Address column
    if (!addressItem) {
        return {};
    }
    QString address = addressItem->data(Qt::UserRole).toString();
    if (address.isEmpty()) {
        address = addressItem->text();
    }
    return address;
}

bool DigiDollarReceiveWidget::getSelectedRequest(RecentRequestEntry& entry) const
{
    return requestFromRow(selectedRow(), entry);
}

bool DigiDollarReceiveWidget::requestFromRow(int row, RecentRequestEntry& entry) const
{
    const auto address = addressFromRow(row);
    if (!m_walletModel || !IsCurrentNetworkDigiDollarAddress(address)) return false;
    const auto* item = m_requestsTable->item(row, 3);
    entry = item->data(REQUEST_ROLE).value<RecentRequestEntry>();
    return entry.id > 0 && entry.id == item->data(Qt::UserRole + 1).toLongLong() && entry.recipient.address == address;
}

bool DigiDollarReceiveWidget::editDigiDollarRequest(int row)
{
    RecentRequestEntry entry;
    if (!requestFromRow(row, entry)) {
        Q_EMIT message(tr("Error"), tr("Selected DigiDollar request was not found"), QMessageBox::Critical);
        return false;
    }

    QDialog dialog(this, GUIUtil::dialog_flags);
    dialog.setWindowTitle(tr("Edit DigiDollar Payment Request"));

    QGridLayout* layout = new QGridLayout(&dialog);
    QLabel* labelLabel = new QLabel(tr("&Label:"), &dialog);
    QLineEdit* labelEdit = new QLineEdit(entry.recipient.label, &dialog);
    labelEdit->setObjectName("ddRequestLabelEdit");
    labelLabel->setBuddy(labelEdit);

    const bool cents = displayCents();
    auto* amountLabel = new QLabel(tr("&Amount (%1):").arg(m_amountUnit->currentText()), &dialog);
    auto* amountEdit = new QLineEdit(&dialog);
    amountEdit->setObjectName("ddRequestAmountEdit");
    if (entry.recipient.amount != 0) amountEdit->setText(FormatRequestAmount(entry.recipient.amount, cents));
    amountLabel->setBuddy(amountEdit);

    QLabel* messageLabel = new QLabel(tr("&Message:"), &dialog);
    QLineEdit* messageEdit = new QLineEdit(entry.recipient.message, &dialog);
    messageEdit->setObjectName("ddRequestMessageEdit");
    messageLabel->setBuddy(messageEdit);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    auto* address = new QLineEdit(entry.recipient.address, &dialog);
    address->setReadOnly(true);
    layout->addWidget(address, 0, 0, 1, 2);
    layout->addWidget(labelLabel, 1, 0);
    layout->addWidget(labelEdit, 1, 1);
    layout->addWidget(amountLabel, 2, 0);
    layout->addWidget(amountEdit, 2, 1);
    layout->addWidget(messageLabel, 3, 0);
    layout->addWidget(messageEdit, 3, 1);
    layout->addWidget(buttons, 4, 0, 1, 2);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    const bool rename = entry.recipient.label != labelEdit->text();
    entry.recipient.label = labelEdit->text();
    entry.recipient.message = messageEdit->text();
    if (!ParseDigiDollarRequestAmount(amountEdit->text(), cents, entry.recipient.amount) ||
        DigiDollarReceiveRequestDialog::paymentLink(entry.recipient).isEmpty()) {
        Q_EMIT message(tr("Invalid payment link"), tr("Check the text length and amount (1.00 to 100,000.00 DD or blank)."), QMessageBox::Warning);
        return false;
    }

    if (!m_walletModel->getRecentRequestsTableModel()->updateRequest(entry)) {
        updateRecentRequests();
        Q_EMIT message(tr("Error"), tr("Failed to update DigiDollar payment request"), QMessageBox::Critical);
        return false;
    }
    if (rename && !m_walletModel->wallet().setAddressBook(DecodeDigiDollarAddress(entry.recipient.address.toStdString()),
                                                          entry.recipient.label.toStdString(), wallet::AddressPurpose::DIGIDOLLAR)) {
        Q_EMIT message(tr("Address book"), tr("The request was saved, but the address book label could not be updated."), QMessageBox::Warning);
    }
    updateRecentRequests();
    return true;
}

void DigiDollarReceiveWidget::showContextMenu(const QPoint &point)
{
    const int row = m_requestsTable->rowAt(point.y());
    if (row < 0) return;
    m_requestsTable->setCurrentCell(row, 0, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    RecentRequestEntry entry;
    if (!getSelectedRequest(entry)) {
        return;
    }

    // Enable/disable menu items based on data availability
    QList<QAction*> actions = m_contextMenu->actions();
    if (actions.size() >= 7) {
        // Copy label - disable if empty
        actions[4]->setEnabled(!entry.recipient.label.isEmpty());
        // Copy message - disable if empty
        actions[5]->setEnabled(!entry.recipient.message.isEmpty());
        // Copy amount - disable if zero
        actions[6]->setEnabled(entry.recipient.amount > 0);
    }

    m_contextMenu->exec(QCursor::pos());
}

void DigiDollarReceiveWidget::copyURI()
{
    RecentRequestEntry entry;
    if (!getSelectedRequest(entry)) {
        return;
    }

    const auto uri = DigiDollarReceiveRequestDialog::paymentLink(entry.recipient);
    if (uri.isEmpty()) {
        Q_EMIT message(tr("Payment link"), tr("Check the address, text length and amount (1.00 to 100,000.00 DD or blank)."), QMessageBox::Warning);
        return;
    }
    GUIUtil::setClipboard(uri);
}

void DigiDollarReceiveWidget::copyAddress()
{
    RecentRequestEntry entry;
    if (!getSelectedRequest(entry)) {
        return;
    }

    GUIUtil::setClipboard(entry.recipient.address);
}

void DigiDollarReceiveWidget::copyLabel()
{
    RecentRequestEntry entry;
    if (!getSelectedRequest(entry)) {
        return;
    }

    GUIUtil::setClipboard(entry.recipient.label);
}

void DigiDollarReceiveWidget::copyMessage()
{
    RecentRequestEntry entry;
    if (!getSelectedRequest(entry)) {
        return;
    }

    GUIUtil::setClipboard(entry.recipient.message);
}

void DigiDollarReceiveWidget::copyAmount()
{
    RecentRequestEntry entry;
    if (!getSelectedRequest(entry)) {
        return;
    }

    if (entry.recipient.amount > 0) {
        GUIUtil::setClipboard(FormatRequestAmount(entry.recipient.amount, displayCents()));
    }
}

void DigiDollarReceiveWidget::editRequest()
{
    onEditRequestClicked();
}
