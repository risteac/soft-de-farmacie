#include "BazaDateSQLite.hpp"
#include "Exceptii.hpp"

// ---- StatementSQLite ----

StatementSQLite::StatementSQLite(sqlite3* db, const std::string& sql) {
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        throw EroareBazaDate("Eroare prepare SQLite: " + std::string(sqlite3_errmsg(db)));
    }
}

StatementSQLite::~StatementSQLite() {
    if (stmt) sqlite3_finalize(stmt);
}

void StatementSQLite::bindInt(int idx, int val) {
    if (sqlite3_bind_int(stmt, idx, val) != SQLITE_OK) {
        throw EroareBazaDate("Eroare bindInt SQLite!");
    }
}

void StatementSQLite::bindDouble(int idx, double val) {
    if (sqlite3_bind_double(stmt, idx, val) != SQLITE_OK) {
        throw EroareBazaDate("Eroare bindDouble SQLite!");
    }
}

void StatementSQLite::bindText(int idx, const std::string& val) {
    if (sqlite3_bind_text(stmt, idx, val.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK) {
        throw EroareBazaDate("Eroare bindText SQLite!");
    }
}

int StatementSQLite::step() {
    const int rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW && rc != SQLITE_DONE) {
        throw EroareBazaDate("Eroare step SQLite: " +
                             std::string(sqlite3_errmsg(sqlite3_db_handle(stmt))));
    }
    return rc;
}

void StatementSQLite::exec() {
    if (step() != SQLITE_DONE) {
        throw EroareBazaDate("Eroare executie statement SQLite!");
    }
}

int StatementSQLite::colInt(int col) const { return sqlite3_column_int(stmt, col); }
double StatementSQLite::colDouble(int col) const { return sqlite3_column_double(stmt, col); }

std::string StatementSQLite::colText(int col) const {
    const unsigned char* txt = sqlite3_column_text(stmt, col);
    return txt ? reinterpret_cast<const char*>(txt) : "";
}

// ---- MedicamentCatalog ----

std::ostream& operator<<(std::ostream& os, const MedicamentCatalog& mc) {
    os << "[" << mc.id << "] " << mc.medicament;
    return os;
}

// ---- BazaDateSQLite ----

void BazaDateSQLite::initializeazaSchema() {
    executaSQL("PRAGMA foreign_keys = ON;");

    executaSQL(R"SQL(
        CREATE TABLE IF NOT EXISTS medicamente (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            nume TEXT NOT NULL,
            tip INTEGER NOT NULL,
            pret REAL NOT NULL CHECK(pret >= 0),
            necesita_reteta INTEGER NOT NULL CHECK(necesita_reteta IN (0, 1)),
            acoperire_cnas REAL NOT NULL CHECK(acoperire_cnas >= 0 AND acoperire_cnas <= 100),
            UNIQUE(nume, tip)
        );

        CREATE TABLE IF NOT EXISTS loturi (
            numar_lot TEXT PRIMARY KEY,
            medicament_id INTEGER NOT NULL,
            cantitate INTEGER NOT NULL CHECK(cantitate >= 0),
            data_expirare TEXT NOT NULL,
            retras INTEGER NOT NULL CHECK(retras IN (0, 1)),
            FOREIGN KEY(medicament_id) REFERENCES medicamente(id) ON DELETE CASCADE
        );

        CREATE TABLE IF NOT EXISTS clienti (
            id_client TEXT PRIMARY KEY,
            nume TEXT NOT NULL,
            este_asigurat_cnas INTEGER NOT NULL CHECK(este_asigurat_cnas IN (0, 1)),
            are_reteta_valida INTEGER NOT NULL CHECK(are_reteta_valida IN (0, 1)),
            reducere_fidelitate REAL NOT NULL CHECK(reducere_fidelitate >= 0 AND reducere_fidelitate <= 100),
            buget REAL NOT NULL CHECK(buget >= 0)
        );

        CREATE TABLE IF NOT EXISTS cos_cumparaturi (
            client_id TEXT NOT NULL,
            medicament_id INTEGER NOT NULL,
            cantitate INTEGER NOT NULL CHECK(cantitate > 0),
            PRIMARY KEY(client_id, medicament_id),
            FOREIGN KEY(client_id) REFERENCES clienti(id_client) ON DELETE CASCADE,
            FOREIGN KEY(medicament_id) REFERENCES medicamente(id) ON DELETE CASCADE
        );

        CREATE TABLE IF NOT EXISTS bonuri_fiscale (
            numar_bon INTEGER PRIMARY KEY AUTOINCREMENT,
            client_id TEXT NOT NULL,
            nume_client TEXT NOT NULL,
            data_emitere TEXT NOT NULL,
            total_brut REAL NOT NULL,
            total_economisit REAL NOT NULL,
            total_de_plata REAL NOT NULL,
            FOREIGN KEY(client_id) REFERENCES clienti(id_client)
        );

        CREATE TABLE IF NOT EXISTS linii_bon (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            numar_bon INTEGER NOT NULL,
            nume_medicament TEXT NOT NULL,
            tip INTEGER NOT NULL,
            cantitate INTEGER NOT NULL,
            pret_catalog REAL NOT NULL,
            pret_final REAL NOT NULL,
            subtotal REAL NOT NULL,
            FOREIGN KEY(numar_bon) REFERENCES bonuri_fiscale(numar_bon) ON DELETE CASCADE
        );

        CREATE TABLE IF NOT EXISTS angajati (
            id_angajat TEXT PRIMARY KEY,
            rol TEXT NOT NULL,
            nume TEXT NOT NULL,
            salariu_baza REAL NOT NULL CHECK(salariu_baza > 0),
            date_specifice TEXT NOT NULL
        );
    )SQL");
}

BazaDateSQLite::BazaDateSQLite(const std::string& caleFisier) : caleFisier(caleFisier) {
    if (caleFisier.empty()) {
        throw EroareValidareDate("Calea bazei de date nu poate fi goala!");
    }
    if (sqlite3_open(caleFisier.c_str(), &db) != SQLITE_OK) {
        const std::string err = db ? sqlite3_errmsg(db) : "eroare necunoscuta";
        if (db) sqlite3_close(db);
        throw EroareBazaDate("Nu s-a putut deschide baza de date SQLite: " + err);
    }
    initializeazaSchema();
}

BazaDateSQLite::~BazaDateSQLite() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
}

const std::string& BazaDateSQLite::getCaleFisier() const { return caleFisier; }

void BazaDateSQLite::executaSQL(const std::string& sql) {
    char* errMsg = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
        const std::string err = errMsg ? errMsg : "eroare SQL";
        sqlite3_free(errMsg);
        throw EroareBazaDate("Eroare SQLite exec: " + err);
    }
}

StatementSQLite BazaDateSQLite::pregateste(const std::string& sql) const {
    return StatementSQLite(db, sql);
}

long long BazaDateSQLite::ultimulIdInserat() const {
    return sqlite3_last_insert_rowid(db);
}

int BazaDateSQLite::randuriAfectate() const {
    return sqlite3_changes(db);
}

int BazaDateSQLite::asiguraMedicament(const Medicament& med) {
    int idExistent = -1;
    {
        auto sel = pregateste("SELECT id FROM medicamente WHERE nume = ? AND tip = ?;");
        sel.bindText(1, med.getNume());
        sel.bindInt(2, static_cast<int>(med.getTipMedicament()));
        if (sel.step() == SQLITE_ROW) {
            idExistent = sel.colInt(0);
        }
    }

    if (idExistent != -1) {
        auto upd = pregateste(R"SQL(
            UPDATE medicamente
            SET pret = ?, necesita_reteta = ?, acoperire_cnas = ?
            WHERE id = ?;
        )SQL");
        upd.bindDouble(1, med.getPret());
        upd.bindInt(2, med.getNecesitaRetetaMedicala() ? 1 : 0);
        upd.bindDouble(3, med.getAcoperireDeCnas());
        upd.bindInt(4, idExistent);
        upd.exec();
        return idExistent;
    }

    auto ins = pregateste(R"SQL(
        INSERT INTO medicamente (nume, tip, pret, necesita_reteta, acoperire_cnas)
        VALUES (?, ?, ?, ?, ?);
    )SQL");
    ins.bindText(1, med.getNume());
    ins.bindInt(2, static_cast<int>(med.getTipMedicament()));
    ins.bindDouble(3, med.getPret());
    ins.bindInt(4, med.getNecesitaRetetaMedicala() ? 1 : 0);
    ins.bindDouble(5, med.getAcoperireDeCnas());
    ins.exec();

    return static_cast<int>(ultimulIdInserat());
}

Medicament BazaDateSQLite::aplicaReducereMedicament(int id, double procent) {
    Medicament med = cautaMedicamentDupaId(id);
    med.aplicaReducere(procent);
    asiguraMedicament(med);
    return med;
}

std::vector<MedicamentCatalog> BazaDateSQLite::getToateMedicamentele() const {
    std::vector<MedicamentCatalog> rez;
    auto st = pregateste(
        "SELECT id, pret, nume, tip, necesita_reteta, acoperire_cnas "
        "FROM medicamente ORDER BY id ASC;");
    while (st.step() == SQLITE_ROW) {
        Medicament m(st.colDouble(1), st.colText(2), st.colInt(3),
                     st.colInt(4) != 0, st.colDouble(5));
        rez.push_back(MedicamentCatalog{st.colInt(0), m});
    }
    return rez;
}

Medicament BazaDateSQLite::cautaMedicamentDupaId(int id) const {
    auto st = pregateste(
        "SELECT pret, nume, tip, necesita_reteta, acoperire_cnas "
        "FROM medicamente WHERE id = ?;");
    st.bindInt(1, id);
    if (st.step() == SQLITE_ROW) {
        return Medicament(st.colDouble(0), st.colText(1), st.colInt(2),
                          st.colInt(3) != 0, st.colDouble(4));
    }
    throw EroareValidareDate("Nu exista niciun medicament cu ID-ul " + std::to_string(id) + "!");
}

std::ostream& operator<<(std::ostream& os, const BazaDateSQLite& bd) {
    os << "BazaDateSQLite [fisier: " << bd.caleFisier << ", status: conectat]";
    return os;
}

// ---- TranzactieSQLite ----

TranzactieSQLite::TranzactieSQLite(BazaDateSQLite& db) : db(db) {
    db.executaSQL("BEGIN IMMEDIATE TRANSACTION;");
}

void TranzactieSQLite::commit() {
    db.executaSQL("COMMIT;");
    finalizata = true;
}

TranzactieSQLite::~TranzactieSQLite() {
    if (!finalizata) {
        try {
            db.executaSQL("ROLLBACK;");
        } catch (...) {}
    }
}