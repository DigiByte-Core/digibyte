// Copyright (c) 2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <digidollar/paymentlink.h>

#include <base58.h>
#include <univalue/include/univalue_utffilter.h>
#include <util/strencodings.h>

#include <utility>

namespace DigiDollar {
namespace {

bool ValidText(std::string_view text)
{
    std::string normalized;
    JSONUTF8StringFilter filter(normalized);
    for (unsigned char ch : text) {
        if (ch < 32 || ch == 127) return false;
        filter.push_back(ch);
    }
    return filter.finalize() && normalized == text;
}

std::optional<std::string> DecodeParameter(std::string_view encoded)
{
    std::string value;
    value.reserve(encoded.size());
    for (size_t i{0}; i < encoded.size(); ++i) {
        char ch{encoded[i]};
        if (ch == '%') {
            if (encoded.size() - i < 3) return std::nullopt;
            const int high{HexDigit(encoded[i + 1])};
            const int low{HexDigit(encoded[i + 2])};
            if (high < 0 || low < 0) return std::nullopt;
            ch = static_cast<char>(high * 16 + low);
            i += 2;
        }
        if (ch == '\0') return std::nullopt;
        value.push_back(ch);
    }
    if (!ValidText(value)) return std::nullopt;
    return value;
}

std::string EncodeParameter(std::string_view value)
{
    constexpr std::string_view hex{"0123456789ABCDEF"};
    std::string encoded;
    for (const unsigned char ch : value) {
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
            ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            encoded.push_back(ch);
        } else {
            encoded.push_back('%');
            encoded.push_back(hex[ch >> 4]);
            encoded.push_back(hex[ch & 15]);
        }
    }
    return encoded;
}

} // namespace

bool IsPaymentAmount(CAmount cents)
{
    return cents >= MIN_PAYMENT_CENTS && cents <= MAX_DD_RPC_AMOUNT_CENTS;
}

std::optional<CAmount> ParsePaymentAmount(std::string_view text)
{
    const auto point = text.find('.');
    if (point != std::string_view::npos) {
        while (text.size() > point + 3 && text.back() == '0') text.remove_suffix(1);
    }
    const auto parsed = ParseDDAmount(text, DDAmountUnit::DOLLARS, MAX_DD_RPC_AMOUNT_CENTS);
    if (!parsed.ok() || !IsPaymentAmount(parsed.cents)) return std::nullopt;
    return parsed.cents;
}

std::optional<PaymentParameters> DecodePaymentQuery(std::string_view query)
{
    PaymentParameters fields;
    while (!query.empty()) {
        const auto amp = query.find('&');
        const auto item = query.substr(0, amp);
        const auto eq = item.find('=');
        if (eq == std::string_view::npos || eq == 0) return std::nullopt;
        auto key = DecodeParameter(item.substr(0, eq));
        auto value = DecodeParameter(item.substr(eq + 1));
        if (!key || !value || !fields.emplace(*key, *value).second) return std::nullopt;
        if (amp == std::string_view::npos) break;
        query.remove_prefix(amp + 1);
        if (query.empty()) return std::nullopt;
    }
    return fields;
}

std::optional<PaymentLink> ReadPaymentFields(std::string_view address, PaymentParameters& fields)
{
    PaymentLink link;
    link.address = address;
    if (auto amount = fields.extract("amount")) {
        link.amount_cents = ParsePaymentAmount(amount.mapped());
        if (!link.amount_cents) return std::nullopt;
    }
    if (auto label = fields.extract("label")) link.label = std::move(label.mapped());
    if (auto message = fields.extract("message")) link.message = std::move(message.mapped());
    return link;
}

std::optional<PaymentLink> ParsePaymentLink(std::string_view uri)
{
    if (uri.size() > MAX_PAYMENT_LINK_BYTES || uri.substr(0, PAYMENT_SCHEME.size()) != PAYMENT_SCHEME ||
        uri.find('#') != std::string_view::npos || uri.find('\0') != std::string_view::npos) return std::nullopt;
    uri.remove_prefix(PAYMENT_SCHEME.size());
    const auto sep = uri.find('?');
    const auto address = uri.substr(0, sep);
    if (!CDigiDollarAddress::IsValidDigiDollarAddress(std::string{address})) return std::nullopt;
    auto fields = DecodePaymentQuery(sep == std::string_view::npos ? std::string_view{} : uri.substr(sep + 1));
    if (!fields) return std::nullopt;
    auto link = ReadPaymentFields(address, *fields);
    if (!fields->empty()) return std::nullopt;
    return link;
}

std::optional<std::string> FormatPaymentQuery(const PaymentLink& request)
{
    if (request.label.size() > MAX_PAYMENT_LINK_BYTES || request.message.size() > MAX_PAYMENT_LINK_BYTES ||
        !ValidText(request.label) || !ValidText(request.message)) return std::nullopt;
    std::string uri;
    char separator{'?'};
    const auto append = [&](const char* name, const std::string& value) {
        uri += separator;
        separator = '&';
        uri += name;
        uri += '=';
        uri += EncodeParameter(value);
    };
    if (request.amount_cents) {
        if (!IsPaymentAmount(*request.amount_cents)) return std::nullopt;
        append("amount", FormatDDAmountDollars(*request.amount_cents));
    }
    if (!request.label.empty()) append("label", request.label);
    if (!request.message.empty()) append("message", request.message);
    if (uri.size() > MAX_PAYMENT_LINK_BYTES) return std::nullopt;
    return uri;
}

std::optional<std::string> FormatPaymentLink(const PaymentLink& request)
{
    if (request.address.size() > MAX_PAYMENT_LINK_BYTES ||
        !CDigiDollarAddress::IsValidDigiDollarAddress(request.address)) return std::nullopt;
    const auto query = FormatPaymentQuery(request);
    if (!query || PAYMENT_SCHEME.size() + request.address.size() + query->size() > MAX_PAYMENT_LINK_BYTES) return std::nullopt;
    return std::string{PAYMENT_SCHEME} + request.address + *query;
}

} // namespace DigiDollar
