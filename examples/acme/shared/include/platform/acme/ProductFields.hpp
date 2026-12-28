#pragma once

#include <platform/kernel/Decimal.hpp>
#include <platform/kernel/FieldKey.hpp>

namespace platform::acme {

// Скидка на товар в процентах: поле в trade::Product. Имя поля в чужом Record начинается с имени
// своего модуля.
inline constexpr kernel::FieldKey<kernel::Decimal> kDiscount{"acme_discount"};

} // namespace platform::acme
