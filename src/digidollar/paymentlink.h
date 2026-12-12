// Copyright (c) 2026 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef DIGIBYTE_DIGIDOLLAR_PAYMENTLINK_H
#define DIGIBYTE_DIGIDOLLAR_PAYMENTLINK_H

#include <digidollar/amount.h>

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace DigiDollar {

inline constexpr std::string_view PAYMENT_SCHEME{"digidollar:"};
inline constexpr size_t MAX_PAYMENT_LINK_BYTES{2048};
inline constexpr CAmount MIN_PAYMENT_CENTS{100};

struct PaymentLink {
    std::string address;
    std::optional<CAmount> amount_cents;
    std::string label;
    std::string message;
};

/** Parse decimal dollars, accepting redundant fractional zeros from older QR codes. */
std::optional<CAmount> ParsePaymentAmount(std::string_view text);
bool IsPaymentAmount(CAmount cents);

using PaymentParameters = std::map<std::string, std::string>;
/** Decode once, before interpreting keys. Reject ambiguous and malformed parameters. */
std::optional<PaymentParameters> DecodePaymentQuery(std::string_view query);
/** Read standard fields, leaving unrecognized parameters for the caller to reject. */
std::optional<PaymentLink> ReadPaymentFields(std::string_view address, PaymentParameters& fields);
/** Encode just the optional fields, including the leading question mark if present. */
std::optional<std::string> FormatPaymentQuery(const PaymentLink& request);
/** These helpers are network independent. Callers must validate the address on the active chain. */
std::optional<PaymentLink> ParsePaymentLink(std::string_view uri);
std::optional<std::string> FormatPaymentLink(const PaymentLink& request);

} // namespace DigiDollar

#endif // DIGIBYTE_DIGIDOLLAR_PAYMENTLINK_H
