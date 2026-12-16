#include <platform/storage/TableDefinition.hpp>
#include <platform/trade/TradeMigrations.hpp>

namespace platform::trade {

using kernel::FieldSet;
using kernel::FieldType;
using namespace storage;

// Имена и типы записаны буквально, а не взяты из TradeModule.hpp: шаг описывает таблицы на момент
// выпуска и не должен меняться вместе с Record.
ModuleMigrations tradeMigrations() {
    return {
        "trade",
        {
            {1,
             "create_tables",
             {
                 CreateTables{{
                     recordTable("trade_unit", FieldSet({
                                                   {"title", FieldType::string(50)},
                                               })),
                     recordTable("trade_product", FieldSet({
                                                      {"title", FieldType::string(200)},
                                                      {"unit", FieldType::reference("trade_unit")},
                                                  })),
                     recordTable("trade_receipt", FieldSet({
                                                      {"date", FieldType::date()},
                                                      {"comment", FieldType::text()},
                                                  })),
                     tablePartTable("trade_receipt", "lines",
                                    FieldSet({
                                        {"product", FieldType::reference("trade_product")},
                                        {"quantity", FieldType::decimal(15, 3)},
                                        {"price", FieldType::decimal(15, 2)},
                                    })),
                 }},
             },
             // На пользователей ссылаются авторы всех записей.
             {{"platform", 1}}},
        },
    };
}

} // namespace platform::trade
