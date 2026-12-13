// Copyright (c) 2009-2022 The Bitcoin Core developers
// Copyright (c) 2014-2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#include <qt/recentrequeststablemodel.h>

#include <qt/digibyteunits.h>
#include <qt/guiutil.h>
#include <qt/optionsmodel.h>
#include <qt/walletmodel.h>

#include <base58.h>
#include <clientversion.h>
#include <interfaces/wallet.h>
#include <key_io.h>
#include <streams.h>
#include <util/string.h>

#include <algorithm>
#include <limits>
#include <map>
#include <utility>

#include <QLatin1Char>
#include <QLatin1String>

namespace {
bool IsDigiDollarReceiveRequestAddress(const QString& address)
{
    return CDigiDollarAddress::IsValidDigiDollarAddress(address.toStdString());
}

CTxDestination DecodeReceiveRequestDestination(const QString& address)
{
    const std::string address_str{address.toStdString()};
    if (CDigiDollarAddress::IsValidDigiDollarAddress(address_str)) {
        return DecodeDigiDollarAddress(address_str);
    }
    return DecodeDestination(address_str);
}

bool WriteRequest(WalletModel& wallet, const RecentRequestEntry& entry)
{
    const auto& address = entry.recipient.address;
    if (entry.id <= 0) return false;
    if (IsDigiDollarReceiveRequestAddress(address)) {
        if (!CDigiDollarAddress::IsValidDigiDollarAddressForCurrentNetwork(address.toStdString())) return false;
    } else if (!IsValidDestinationString(address.toStdString())) {
        return false;
    }
    DataStream stream{};
    stream << entry;
    return wallet.wallet().setAddressReceiveRequest(DecodeReceiveRequestDestination(address), ToString(entry.id), stream.str());
}
} // namespace

RecentRequestsTableModel::RecentRequestsTableModel(WalletModel *parent) :
    QAbstractTableModel(parent), walletModel(parent)
{
    // Load entries from wallet
    for (const std::string& request : parent->wallet().getAddressReceiveRequests()) {
        addNewRequest(request);
    }

    /* These columns must match the indices in the ColumnIndex enumeration */
    columns << tr("Date") << tr("Label") << tr("Message") << getAmountTitle() << tr("Address");

    connect(walletModel->getOptionsModel(), &OptionsModel::displayUnitChanged, this, &RecentRequestsTableModel::updateDisplayUnit);
}

RecentRequestsTableModel::~RecentRequestsTableModel() = default;

int RecentRequestsTableModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return list.length();
}

int RecentRequestsTableModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return columns.length();
}

QVariant RecentRequestsTableModel::data(const QModelIndex &index, int role) const
{
    if(!index.isValid() || index.row() >= list.length())
        return QVariant();

    if(role == Qt::DisplayRole || role == Qt::EditRole)
    {
        const RecentRequestEntry *rec = &list[index.row()];
        switch(index.column())
        {
        case Date:
            return GUIUtil::dateTimeStr(rec->date);
        case Label:
            if(rec->recipient.label.isEmpty() && role == Qt::DisplayRole)
            {
                return tr("(no label)");
            }
            else
            {
                return rec->recipient.label;
            }
        case Message:
            if(rec->recipient.message.isEmpty() && role == Qt::DisplayRole)
            {
                return tr("(no message)");
            }
            else
            {
                return rec->recipient.message;
            }
        case Address:
            return rec->recipient.address;
        case Amount:
            if (rec->recipient.amount == 0 && role == Qt::DisplayRole)
                return tr("(no amount requested)");
            else if (role == Qt::EditRole)
                return DigiByteUnits::format(walletModel->getOptionsModel()->getDisplayUnit(), rec->recipient.amount, false, DigiByteUnits::SeparatorStyle::NEVER);
            else
                return DigiByteUnits::format(walletModel->getOptionsModel()->getDisplayUnit(), rec->recipient.amount);
        }
    }
    else if (role == Qt::TextAlignmentRole)
    {
        if (index.column() == Amount)
            return (int)(Qt::AlignRight|Qt::AlignVCenter);
    }
    return QVariant();
}

QVariant RecentRequestsTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if(orientation == Qt::Horizontal)
    {
        if(role == Qt::DisplayRole && section < columns.size())
        {
            return columns[section];
        }
    }
    return QVariant();
}

/** Updates the column title to "Amount (DisplayUnit)" and emits headerDataChanged() signal for table headers to react. */
void RecentRequestsTableModel::updateAmountColumnTitle()
{
    columns[Amount] = getAmountTitle();
    Q_EMIT headerDataChanged(Qt::Horizontal,Amount,Amount);
}

/** Gets title for amount column including current display unit if optionsModel reference available. */
QString RecentRequestsTableModel::getAmountTitle()
{
    if (!walletModel->getOptionsModel()) return {};
    return tr("Requested") +
           QLatin1String(" (") +
           DigiByteUnits::shortName(this->walletModel->getOptionsModel()->getDisplayUnit()) +
           QLatin1Char(')');
}

QModelIndex RecentRequestsTableModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent)) return {};
    return createIndex(row, column);
}

bool RecentRequestsTableModel::removeRows(int row, int count, const QModelIndex& parent)
{
    if (parent.isValid() || count <= 0 || row < 0 || row > list.size() - count) return false;

    // Each wallet erase is independent. Reflect every successful erase even if a later one fails.
    for (int i = row + count - 1; i >= row; --i) {
        const auto& rec = list.at(i);
        if (!walletModel->wallet().setAddressReceiveRequest(DecodeReceiveRequestDestination(rec.recipient.address), ToString(rec.id), "")) return false;
        beginRemoveRows(parent, i, i);
        list.removeAt(i);
        endRemoveRows();
    }
    return true;
}

Qt::ItemFlags RecentRequestsTableModel::flags(const QModelIndex &index) const
{
    return Qt::ItemIsSelectable | Qt::ItemIsEnabled;
}

// called when adding a request from the GUI
int64_t RecentRequestsTableModel::addNewRequest(const SendCoinsRecipient& recipient)
{
    if (nReceiveRequestsMaxId == std::numeric_limits<int64_t>::max()) return 0;
    RecentRequestEntry entry;
    entry.id = nReceiveRequestsMaxId + 1;
    entry.date = QDateTime::currentDateTime();
    entry.recipient = recipient;
    if (!WriteRequest(*walletModel, entry)) return 0;

    nReceiveRequestsMaxId = entry.id;
    if (!IsDigiDollarReceiveRequestAddress(recipient.address)) addNewRequest(entry);
    return entry.id;
}

int RecentRequestsTableModel::findRequest(const QString& address, int64_t id) const
{
    for (int i = 0; i < list.size(); ++i) {
        if (list.at(i).id == id && list.at(i).recipient.address == address) return i;
    }
    return -1;
}

bool RecentRequestsTableModel::updateRequest(const RecentRequestEntry& entry)
{
    // DD requests are displayed by DigiDollarReceiveWidget, outside this table.
    if (IsDigiDollarReceiveRequestAddress(entry.recipient.address)) return WriteRequest(*walletModel, entry);
    const int row = findRequest(entry.recipient.address, entry.id);
    if (row < 0) return false;
    auto updated = list.at(row);
    updated.recipient.label = entry.recipient.label;
    updated.recipient.message = entry.recipient.message;
    updated.recipient.amount = entry.recipient.amount;
    if (!WriteRequest(*walletModel, updated)) return false;
    list[row] = updated;
    Q_EMIT dataChanged(index(row, Label), index(row, Amount));
    return true;
}

// called from ctor when loading from wallet
void RecentRequestsTableModel::addNewRequest(const std::string &recipient)
{
    std::vector<uint8_t> data(recipient.begin(), recipient.end());
    DataStream ss{data};

    RecentRequestEntry entry;
    try {
        ss >> entry;
    } catch (const std::exception&) {
        return;
    }

    if (entry.id <= 0)
        return;

    if (entry.id > nReceiveRequestsMaxId)
        nReceiveRequestsMaxId = entry.id;

    // Filter out DigiDollar addresses - they should NOT appear in DGB Receive tab
    if (IsDigiDollarReceiveRequestAddress(entry.recipient.address) || !IsValidDestinationString(entry.recipient.address.toStdString())) {
        return;
    }

    addNewRequest(entry);
}

// actually add to table in GUI
void RecentRequestsTableModel::addNewRequest(RecentRequestEntry &recipient)
{
    beginInsertRows(QModelIndex(), 0, 0);
    list.prepend(recipient);
    endInsertRows();
}

void RecentRequestsTableModel::sort(int column, Qt::SortOrder order)
{
    if (list.size() < 2) return;
    // Keep selections tied to requests, including when two requests use the same address.
    Q_EMIT layoutAboutToBeChanged();
    const auto from = persistentIndexList();
    const auto previous = list;
    std::stable_sort(list.begin(), list.end(), RecentRequestEntryLessThan(column, order));
    std::map<std::pair<QString, int64_t>, int> rows;
    for (int i = 0; i < list.size(); ++i) rows.emplace(std::make_pair(list.at(i).recipient.address, list.at(i).id), i);
    QModelIndexList to;
    for (const auto& idx : from) {
        const auto& rec = previous.at(idx.row());
        to.append(index(rows.at({rec.recipient.address, rec.id}), idx.column()));
    }
    changePersistentIndexList(from, to);
    Q_EMIT layoutChanged();
}

void RecentRequestsTableModel::updateDisplayUnit()
{
    if (!list.isEmpty()) Q_EMIT dataChanged(index(0, Amount), index(list.size() - 1, Amount));
    updateAmountColumnTitle();
}

bool RecentRequestEntryLessThan::operator()(const RecentRequestEntry& left, const RecentRequestEntry& right) const
{
    const RecentRequestEntry* pLeft = &left;
    const RecentRequestEntry* pRight = &right;
    if (order == Qt::DescendingOrder)
        std::swap(pLeft, pRight);

    switch(column)
    {
    case RecentRequestsTableModel::Date:
        return pLeft->date.toSecsSinceEpoch() < pRight->date.toSecsSinceEpoch();
    case RecentRequestsTableModel::Label:
        return pLeft->recipient.label < pRight->recipient.label;
    case RecentRequestsTableModel::Message:
        return pLeft->recipient.message < pRight->recipient.message;
    case RecentRequestsTableModel::Address:
        return pLeft->recipient.address < pRight->recipient.address;
    case RecentRequestsTableModel::Amount:
        return pLeft->recipient.amount < pRight->recipient.amount;
    default:
        return pLeft->id < pRight->id;
    }
}
