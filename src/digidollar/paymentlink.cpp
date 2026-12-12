// Copyright (c) 2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <digidollar/paymentlink.h>

#include <base58.h>

namespace DigiDollar {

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

std::optional<std::string> FormatPaymentLink(const PaymentLink& request)
{
    if (request.address.size() > MAX_PAYMENT_LINK_BYTES ||
        !CDigiDollarAddress::IsValidDigiDollarAddress(request.address)) return std::nullopt;
    const auto query = FormatPaymentQuery(request);
    if (!query || PAYMENT_SCHEME.size() + request.address.size() + query->size() > MAX_PAYMENT_LINK_BYTES) return std::nullopt;
    return std::string{PAYMENT_SCHEME} + request.address + *query;
}

} // namespace DigiDollar
