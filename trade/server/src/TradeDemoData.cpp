#include <platform/kernel/Date.hpp>
#include <platform/kernel/DateTime.hpp>
#include <platform/kernel/Decimal.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/trade/TradeServerModule.hpp>
#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>
#include <platform/trade/records/Unit.hpp>
#include <platform/trade/records/Warehouse.hpp>

#include <chrono>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <utility>

namespace platform::trade {

namespace {

using kernel::Decimal;
using kernel::Record;
using kernel::Uuid;

constexpr std::uint8_t kUnitIds = 1;
constexpr std::uint8_t kProductIds = 2;
constexpr std::uint8_t kReceiptIds = 3;
constexpr std::uint8_t kWarehouseIds = 4;

// 00000000-0000-7000-8000-00de0000KKNN: KK - Record, NN - номер записи.
constexpr Uuid demoId(std::uint8_t kind, std::uint8_t number) {
    return Uuid(Uuid::Bytes{0, 0, 0, 0, 0, 0, 0x70, 0, 0x80, 0, 0, 0xde, 0, 0, kind, number});
}

kernel::Date december(unsigned day) {
    return kernel::Date(std::chrono::year{2026} / std::chrono::December / std::chrono::day{day});
}

// Записи меняются в памяти, как на клиенте, и после каждого пакета считаются сохранёнными:
// версии в пакетах те, что выдаст сервер новой базе.
class DemoCommits {
public:
    explicit DemoCommits(const kernel::Schema& schema) : schema_(schema) {}

    Record create(std::string_view record, const Uuid& id) const {
        return Record::create(schema_.get(record), id);
    }

    void save(const Uuid& user, std::initializer_list<Record*> records) {
        storage::AuthoredCommit step{user, {Uuid::generateV7()}};
        for (Record* record : records) {
            step.commit.changes.push_back(record->collectChanges());
            record->acceptChanges({record->version() + 1, user, kernel::DateTime::now()});
        }
        commits_.push_back(std::move(step));
    }

    std::vector<storage::AuthoredCommit> take() { return std::move(commits_); }

private:
    const kernel::Schema& schema_;
    std::vector<storage::AuthoredCommit> commits_;
};

Record unit(const DemoCommits& commits, std::uint8_t number, const char* title) {
    Record record = commits.create(Unit::kRecordName, demoId(kUnitIds, number));
    record.set(Unit::kTitle, title);
    return record;
}

Record warehouse(const DemoCommits& commits, std::uint8_t number, const char* title) {
    Record record = commits.create(Warehouse::kRecordName, demoId(kWarehouseIds, number));
    record.set(Warehouse::kTitle, title);
    return record;
}

Record product(const DemoCommits& commits, std::uint8_t number, const char* title,
               const Record& unit) {
    Record record = commits.create(Product::kRecordName, demoId(kProductIds, number));
    record.set(Product::kTitle, title);
    record.set(Product::kUnit, unit.id());
    return record;
}

Record receipt(const DemoCommits& commits, std::uint8_t number, unsigned day,
               const Record& warehouse) {
    Record record = commits.create(Receipt::kRecordName, demoId(kReceiptIds, number));
    record.set(Receipt::kDate, december(day));
    record.set(Receipt::kWarehouse, warehouse.id());
    return record;
}

// Возвращает id новой строки.
Uuid addLine(Record& receipt, const Record& product, Decimal quantity, Decimal price) {
    kernel::Row& row = receipt.tablePart(Receipt::Line::kPartName).addRow();
    row.set(Receipt::Line::kProduct, product.id());
    row.set(Receipt::Line::kQuantity, quantity);
    row.set(Receipt::Line::kPurchasePrice, price);
    return row.id();
}

kernel::Row& line(Record& receipt, const Uuid& id) {
    kernel::Row* row = receipt.tablePart(Receipt::Line::kPartName).findRow(id);
    if (row == nullptr) {
        throw kernel::KernelError("Демо-данные: нет строки " + id.toString());
    }
    return *row;
}

} // namespace

std::vector<storage::AuthoredCommit>
TradeServerModule::demoData(const kernel::Schema& schema) const {
    const Uuid& administrator = kernel::kAdministratorUserId;
    const Uuid& user = kernel::kRegularUserId;
    DemoCommits commits(schema);

    Record piece = unit(commits, 1, "шт");
    Record kilogram = unit(commits, 2, "кг");
    Record meter = unit(commits, 3, "м");
    Record main = warehouse(commits, 1, "Основной склад");
    Record shop = warehouse(commits, 2, "Магазин");
    commits.save(administrator, {&piece, &kilogram, &meter, &main, &shop});

    Record bolt = product(commits, 1, "Болт М8х40", piece);
    Record nut = product(commits, 2, "Гайка М8", piece);
    Record washer = product(commits, 3, "Шайба 8", piece);
    Record cable = product(commits, 4, "Кабель ВВГ 3х2,5", meter);
    Record paint = product(commits, 5, "Краска белая", kilogram);
    commits.save(administrator, {&bolt, &nut, &washer, &cable, &paint});

    Record hardware = receipt(commits, 1, 1, main);
    hardware.set(Receipt::kComment, "Метизы, счёт 145");
    const Uuid boltLine = addLine(hardware, bolt, Decimal(100), Decimal(1250, 2));
    const Uuid nutLine = addLine(hardware, nut, Decimal(100), Decimal(420, 2));
    const Uuid washerLine = addLine(hardware, washer, Decimal(200), Decimal(110, 2));
    commits.save(user, {&hardware});

    Record materials = receipt(commits, 2, 3, main);
    materials.set(Receipt::kComment, "Кабель и краска");
    addLine(materials, cable, Decimal(50), Decimal(8600, 2));
    addLine(materials, paint, Decimal(10), Decimal(45000, 2));
    commits.save(user, {&materials});

    Record mistake = receipt(commits, 3, 5, shop);
    addLine(mistake, bolt, Decimal(20), Decimal(1250, 2));
    commits.save(user, {&mistake});

    // История: товар переименован, поступление поправлено двумя пользователями, ошибочное
    // помечено на удаление.
    nut.set(Product::kTitle, "Гайка М8 оцинкованная");
    commits.save(administrator, {&nut});

    line(hardware, nutLine).set(Receipt::Line::kQuantity, Decimal(150));
    hardware.tablePart(Receipt::Line::kPartName).removeRow(washerLine);
    addLine(hardware, paint, Decimal(2), Decimal(45000, 2));
    commits.save(user, {&hardware});

    line(hardware, boltLine).set(Receipt::Line::kPurchasePrice, Decimal(1190, 2));
    hardware.set(Receipt::kComment, "Метизы, счёт 145, цена болта по договору");
    commits.save(administrator, {&hardware});

    mistake.setDeleted(true);
    commits.save(administrator, {&mistake});

    return commits.take();
}

} // namespace platform::trade
