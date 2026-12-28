#pragma once

#include <platform/kernel/Module.hpp>
#include <platform/kernel/RecordDescriptor.hpp>

#include <vector>

namespace platform::trade {

// Модуль trade версии 1, как он был выпущен. Описание заморожено: тест проверяет переход с
// настоящей прежней версии, а не с той, что получится из нынешних файлов.
class TradeVersion1 final : public kernel::Module {
public:
    kernel::ModuleDescriptor descriptor() const override { return {"trade", {"platform"}}; }

    std::vector<kernel::RecordDescriptor> records() const override {
        using kernel::FieldSet;
        using kernel::FieldType;
        return {
            {"trade_unit", FieldSet({{"title", FieldType::string(50), true}})},
            {"trade_product", FieldSet({
                                  {"title", FieldType::string(200), true},
                                  {"unit", FieldType::reference("trade_unit"), true},
                              })},
            {"trade_receipt",
             FieldSet({
                 {"date", FieldType::date(), true},
                 {"comment", FieldType::text()},
             }),
             {{"lines", FieldSet({
                            {"product", FieldType::reference("trade_product"), true},
                            {"quantity", FieldType::decimal(15, 3), true},
                            {"price", FieldType::decimal(15, 2), true},
                        })}}},
        };
    }
};

} // namespace platform::trade
