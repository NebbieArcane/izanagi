#include "app_i18n.hpp"

#include "version.hpp"

#include <cstring>

#include <QSettings>

namespace {

AppLanguage g_language = AppLanguage::Italian;

struct TranslationEntry {
  const char* key;
  const char* italian;
  const char* english;
};

constexpr TranslationEntry kTranslations[] = {
    {"menu.file", "&File", "&File"},
    {"menu.edit", "&Modifica", "&Edit"},
    {"menu.undo", "Annulla", "Undo"},
    {"menu.redo", "Ripeti", "Redo"},
    {"menu.cut", "Taglia", "Cut"},
    {"menu.copy", "Copia", "Copy"},
    {"menu.paste", "Incolla", "Paste"},
    {"menu.paste_plain", "Incolla testo semplice", "Paste plain text"},
    {"menu.select_all", "Seleziona tutto", "Select all"},
    {"menu.manage_workspaces", "Gestione &workspace...", "Manage &workspaces..."},
    {"menu.open", "&Apri...", "&Open..."},
    {"menu.new_area", "&Nuova area...", "&New area..."},
    {"menu.add_area", "Aggiungi area al workspace...", "Add area to workspace..."},
    {"menu.save_area", "&Salva area", "&Save area"},
    {"menu.save_area_as", "Salva area &come...", "Save area &as..."},
    {"menu.save_all", "Salva &tutto", "Save &all"},
    {"menu.close_area", "C&hiudi area", "&Close area"},
    {"menu.exit", "&Esci", "E&xit"},

    {"menu.view", "&Visualizza", "&View"},
    {"menu.workspace_window", "Finestra workspace", "Workspace window"},
    {"menu.area_windows", "Finestre edit area", "Area edit windows"},
    {"menu.theme", "Tema", "Theme"},
    {"menu.theme_dark", "Scuro", "Dark"},
    {"menu.theme_light", "Chiaro", "Light"},
    {"menu.theme_classic", "Grigio anni '90", "Classic gray"},
    {"menu.workspace_columns", "Colonne workspace", "Workspace columns"},
    {"menu.reset_docks", "Ripristina disposizione pannelli", "Reset panel layout"},
    {"menu.language", "Lingua / Language", "Lingua / Language"},
    {"menu.language_it", "Italiano", "Italiano"},
    {"menu.language_en", "English", "English"},

    {"menu.colors", "&Colori", "&Colors"},
    {"menu.show_color_codes", "Mostra &codici colore", "Show color &codes"},
    {"menu.color_legend", "&Legenda colori...", "Color &legend..."},
    {"menu.insert_color", "&Inserisci codice...", "&Insert code..."},
    {"menu.normalize_ascii", "&Normalizza ASCII nel campo", "&Normalize ASCII in field"},

    {"menu.tools", "&Strumenti", "&Tools"},
    {"menu.validate_area", "&Valida area", "&Validate area"},
    {"menu.align_exits", "Allinea descrizioni uscite (area attiva)",
     "Align exit descriptions (active area)"},
    {"menu.sync_zone_comments", "Sincronizza commenti reset zona (area attiva)",
     "Sync zone reset comments (active area)"},
    {"menu.find_duplicates", "Cerca vnum duplicati nel workspace...",
     "Find duplicate vnums in workspace..."},
    {"menu.special_catalog", "Catalogo special proc...", "Special proc catalog..."},
    {"menu.normalize_room_ascii", "Normalizza ASCII sulla stanza corrente",
     "Normalize ASCII on current room"},
    {"tools.need_area", "Nessuna area aperta.", "No area open."},
    {"tools.need_room", "Seleziona prima una stanza.", "Select a room first."},
    {"tools.align_exits_title", "Allinea descrizioni uscite", "Align exit descriptions"},
    {"tools.align_exits_result",
     "Uscite controllate: %1 - allineate: %2 - gia' ok: %3 - destinazione fuori area: %4",
     "Exits checked: %1 - aligned: %2 - already ok: %3 - destination outside area: %4"},
    {"tools.zone_comments_synced", "Commenti reset zona sincronizzati.",
     "Zone reset comments synced."},
    {"tools.zone_comments_ok", "Commenti reset gia' aggiornati.",
     "Zone reset comments already up to date."},
    {"tools.duplicates_title", "Vnum duplicati nel workspace", "Duplicate vnums in workspace"},
    {"tools.duplicates_need_workspace", "Apri prima un workspace.", "Open a workspace first."},
    {"tools.duplicates_none", "Nessun vnum mob/oggetto duplicato trovato.",
     "No duplicate mob/object vnums found."},
    {"tools.duplicates_found", "Trovati %1 mob e %2 oggetti con vnum duplicato.",
     "Found %1 mob and %2 object duplicate vnum entries."},
    {"tools.duplicates_line", "%1 #%2 in %3", "%1 #%2 in %3"},
    {"specials.title", "Catalogo special proc", "Special proc catalog"},
    {"specials.intro",
     "Lista extra di special proc (WIP o non ancora nel Server), oltre al catalogo "
     "baseline incorporato da feature/comandi-immortali. Salvata nelle impostazioni "
     "di Izanagi e usata dalla validazione insieme al baseline.",
     "Extra special proc names (WIP or not yet in the Server), on top of the embedded "
     "baseline from feature/comandi-immortali. Stored in Izanagi settings and used by "
     "validation with the baseline."},
    {"specials.placeholder", "NomeProcedura", "ProcedureName"},
    {"specials.add", "Aggiungi", "Add"},
    {"specials.remove", "Rimuovi", "Remove"},
    {"specials.count", "Nomi extra: %1 (baseline Server: %2)",
     "Extra names: %1 (Server baseline: %2)"},
    {"specials.invalid_name", "Usa solo lettere, cifre e underscore (non iniziare con una cifra).",
     "Use only letters, digits and underscores (do not start with a digit)."},
    {"specials.in_baseline",
     "'%1' e' gia' nel catalogo baseline Server.",
     "'%1' is already in the Server baseline catalog."},

    {"tab.shops", "Negozi", "Shops"},
    {"shop.toolbar_add", "+ Negozio", "+ Shop"},
    {"shop.add", "Aggiungi negozio...", "Add shop..."},
    {"shop.remove", "Rimuovi negozio", "Remove shop"},
    {"shop.browse", "Sfoglia...", "Browse..."},
    {"shop.help",
     "Negozi (.shp): ogni negozio e' identificato dal mob negoziante (keeper). "
     "Il keeper puo' essere di questa area o di un'altra area del workspace.",
     "Shops (.shp): each shop is identified by its shopkeeper mob (keeper). "
     "The keeper may live in this area or in another workspace area."},
    {"shop.pick_keeper", "Mob negoziante (keeper)", "Shopkeeper mob (keeper)"},
    {"shop.pick_object", "Oggetto venduto", "Object for sale"},
    {"shop.pick_room", "Stanza del negozio", "Shop room"},
    {"shop.keeper_exists", "Esiste gia' un negozio per questo keeper.",
     "A shop already exists for this keeper."},
    {"shop.keeper_unknown", "(mob esterno o sconosciuto)", "(external or unknown mob)"},
    {"shop.keeper_duplicate", "Esiste gia' un altro negozio con questo keeper: valore ignorato.",
     "Another shop already uses this keeper: value ignored."},
    {"shop.keeper_tip", "Vnum del mob negoziante: e' anche la chiave del negozio.",
     "Shopkeeper mob vnum: it is also the shop key."},
    {"shop.confirm_remove", "Rimuovere il negozio del keeper #%1?",
     "Remove the shop for keeper #%1?"},
    {"shop.group.keeper", "Negoziante", "Shopkeeper"},
    {"shop.group.producing", "Oggetti prodotti (sempre in vendita)",
     "Produced objects (always for sale)"},
    {"shop.group.types", "Tipi di oggetto comprati", "Object types bought"},
    {"shop.group.prices", "Prezzi", "Prices"},
    {"shop.group.messages", "Messaggi", "Messages"},
    {"shop.group.hours", "Orari e opzioni", "Hours and options"},
    {"shop.keeper", "Keeper (vnum mob)", "Keeper (mob vnum)"},
    {"shop.in_room", "Stanza (in_room)", "Room (in_room)"},
    {"shop.in_room_tip", "Vnum della stanza del negozio (0 = qualsiasi).",
     "Vnum of the shop room (0 = any)."},
    {"shop.producing_n", "Prodotto %1", "Produced %1"},
    {"shop.producing_tip", "Vnum oggetto, -1 = nessuno.", "Object vnum, -1 = none."},
    {"shop.type_n", "Tipo %1", "Type %1"},
    {"shop.type_none", "-1 - (nessuno)", "-1 - (none)"},
    {"shop.profit_buy", "Moltiplicatore vendita al giocatore", "Sell-to-player multiplier"},
    {"shop.profit_sell", "Moltiplicatore acquisto dal giocatore", "Buy-from-player multiplier"},
    {"shop.profit_buy_tip", "Costo base x questo valore quando il giocatore compra.",
     "Base cost x this value when the player buys."},
    {"shop.profit_sell_tip", "Costo base x questo valore quando il giocatore vende.",
     "Base cost x this value when the player sells."},
    {"shop.msg.no_item1", "Non ha l'oggetto (negoziante)", "Does not have item (keeper)"},
    {"shop.msg.no_item2", "Non ha l'oggetto (giocatore)", "Does not have item (player)"},
    {"shop.msg.do_not_buy", "Non compra questo tipo", "Does not buy this type"},
    {"shop.msg.no_cash1", "Negoziante senza soldi", "Keeper has no cash"},
    {"shop.msg.no_cash2", "Giocatore senza soldi", "Player has no cash"},
    {"shop.msg.buy", "Messaggio acquisto", "Buy message"},
    {"shop.msg.sell", "Messaggio vendita", "Sell message"},
    {"shop.msg_tip", "Testo su una riga. Segnaposto tipici: %s (nome) e %d (monete).",
     "Single-line text. Typical placeholders: %s (name) and %d (coins)."},
    {"shop.open1", "Apertura 1 (ora)", "Open 1 (hour)"},
    {"shop.close1", "Chiusura 1 (ora)", "Close 1 (hour)"},
    {"shop.open2", "Apertura 2 (ora)", "Open 2 (hour)"},
    {"shop.close2", "Chiusura 2 (ora)", "Close 2 (hour)"},
    {"shop.temper1", "Temper 1", "Temper 1"},
    {"shop.temper2", "Temper 2", "Temper 2"},
    {"shop.with_who", "Non commercia con (with_who)", "Will not trade with (with_who)"},
    {"shop.with_who_tip", "Bitvector come nel file .shp.", "Bitvector as stored in the .shp file."},
    {"tab.validation", "Validazione", "Validation"},
    {"validation.hint",
     "Esegui Valida per vedere errori e avvisi. Doppio clic per andare all'entita'.",
     "Run Validate to see errors and warnings. Double-click a row to open the entity."},
    {"validation.none", "Nessun problema rilevato.", "No issues found."},
    {"validation.summary_list",
     "%1 errori, %2 avvisi, %3 info — doppio clic sulla riga per aprire l'entita'",
     "%1 errors, %2 warnings, %3 info — double-click a row to open the entity"},
    {"validation.summary", "Errori: %1 — Avvisi: %2 — Info: %3",
     "Errors: %1 — Warnings: %2 — Info: %3"},
    {"validation.errors", "Errori: %1", "Errors: %1"},
    {"validation.warnings", "Avvisi: %1", "Warnings: %1"},
    {"validation.infos", "Info: %1", "Info: %1"},
    {"validation.area_path", "Area: %1", "Area: %1"},
    {"validation.log_saved", "Log salvato in: %1", "Log saved to: %1"},
    {"validation.copy_all", "Copia tutto", "Copy all"},
    {"validation.title", "Validazione", "Validation"},
    {"validation.report_context", "Report validazione area (Izanagi)",
     "Area validation report (Izanagi)"},
    {"validation.status_ok", "Controllo area OK.", "Area check OK."},
    {"validation.status_ok_warn", "Controllo area OK con %1 avvisi/info.",
     "Area check OK with %1 warnings/info."},
    {"validation.status_errors", "Controllo area: %1 errori.", "Area check: %1 errors."},
    {"validation.kind.room", "Stanze (struttura / uscite)", "Rooms (structure / exits)"},
    {"validation.kind.mob", "Mob", "Mobs"},
    {"validation.kind.obj", "Oggetti", "Objects"},
    {"validation.kind.zone", "Reset / zone", "Resets / zones"},
    {"validation.kind.shop", "Negozi", "Shops"},
    {"validation.kind.spe", "Special proc", "Special procs"},
    {"validation.kind.english", "Testi inglesi (lessico)", "English text (lexicon)"},
    {"validation.kind.other", "Altro", "Other"},
    {"menu.help", "&?", "&?"},
    {"menu.check_updates", "Controlla aggiornamenti...", "Check for updates..."},
    {"menu.check_updates_startup", "Controlla aggiornamenti all'avvio",
     "Check for updates on startup"},
    {"menu.about", "Informazioni su Izanagi...", "About Izanagi..."},
    {"status.updates_on", "Controllo aggiornamenti all'avvio attivo.",
     "Startup update check enabled."},
    {"status.updates_off", "Controllo aggiornamenti all'avvio disattivato.",
     "Startup update check disabled."},
    {"update.title_error", "Aggiornamenti %1", "Updates %1"},
    {"update.check_failed", "Impossibile verificare gli aggiornamenti:\n%1",
     "Unable to check for updates:\n%1"},
    {"update.available_title", "Aggiornamento disponibile", "Update available"},
    {"update.available_body",
     "%1 %2 e' disponibile (versione attuale: %3).\n\n"
     "Scarica il pacchetto e installalo per restare aggiornato.",
     "%1 %2 is available (current version: %3).\n\n"
     "Download the package and install it to stay up to date."},
    {"update.download", "Scarica aggiornamento", "Download update"},
    {"update.later", "Piu' tardi", "Later"},
    {"update.ignore", "Ignora questa versione", "Ignore this version"},
    {"update.up_to_date", "Stai usando l'ultima versione (%1).",
     "You are using the latest version (%1)."},
    {"update.invalid_response", "Risposta release GitHub non valida",
     "Invalid GitHub release response"},
    {"update.no_package", "Nessun pacchetto %1 trovato per questa piattaforma",
     "No %1 package found for this platform"},

    {"ui.workspace", "Workspace", "Workspace"},
    {"ui.edit_area", "Edit area", "Edit area"},
    {"ui.no_area_status", "Nessuna area aperta", "No area open"},
    {"ui.no_area_open",
     "<div style='font-size:15px'><b>Nessuna area aperta</b></div><br>"
     "Doppio clic su un'area nel pannello <b>Workspace</b>,<br>"
     "oppure <b>File &rarr; Apri...</b> / <b>Nuova area</b>.<br><br>"
     "Puoi aprire piu' aree insieme: ognuna ha il suo pannello,<br>"
     "che puoi spostare, affiancare o staccare su un altro schermo.",
     "<div style='font-size:15px'><b>No area open</b></div><br>"
     "Double-click an area in the <b>Workspace</b> panel,<br>"
     "or use <b>File &rarr; Open...</b> / <b>New area</b>.<br><br>"
     "You can open several areas at once: each has its own panel,<br>"
     "which you can move, tile, or detach to another screen."},

    {"ws.manage", "Gestione...", "Manage..."},
    {"ws.manage_tip", "Elenco dei workspace: apri, crea, aggiungi",
     "Workspace list: open, create, add"},
    {"ws.new_area", "Nuova area...", "New area..."},
    {"ws.new_area_tip", "Crea una nuova area dentro questo workspace",
     "Create a new area inside this workspace"},
    {"ws.open_area", "Apri area", "Open area"},
    {"ws.open_area_tip", "Apre l'area selezionata (oppure doppio clic)",
     "Opens the selected area (or double-click)"},
    {"ws.add_area", "Aggiungi area...", "Add area..."},
    {"ws.add_area_tip", "Copia nel workspace un'area presa da un'altra cartella",
     "Copy an area from another folder into this workspace"},
    {"ws.new_project", "Nuovo progetto...", "New project..."},
    {"ws.refresh", "Aggiorna", "Refresh"},

    {"col.folder", "Cartella", "Folder"},
    {"col.name", "Nome", "Name"},
    {"col.author", "Autore", "Author"},
    {"col.zone", "Zona", "Zone"},
    {"col.top_vnum", "Top vnum", "Top vnum"},
    {"col.rooms", "Stanze", "Rooms"},
    {"col.mobs", "Mob", "Mobs"},
    {"col.objects", "Oggetti", "Objects"},

    {"status.color_inserted", "Inserito codice %1.", "Inserted code %1."},
    {"status.color_need_field",
     "Seleziona un campo di testo MUD prima di inserire un colore.",
     "Select a MUD text field before inserting a color."},
    {"status.ascii_need_field", "Seleziona un campo di testo MUD.",
     "Select a MUD text field."},
    {"status.ascii_fixed", "Caratteri non ASCII normalizzati.", "Non-ASCII characters normalized."},
    {"status.ascii_unchanged", "Nessuna modifica necessaria.", "No changes needed."},
    {"status.select_area", "Seleziona prima un'area nell'elenco.",
     "Select an area in the list first."},
    {"status.line_limit_on", "Limite righe impostato a %1 caratteri.",
     "Line limit set to %1 characters."},
    {"status.line_limit_off", "Barra limite caratteri disattivata.",
     "Character limit ruler disabled."},
    {"dialog.line_limit_title", "Limite caratteri per riga", "Characters per line limit"},
    {"dialog.line_limit_text",
     "Numero massimo di caratteri per riga nei testi MUD\n"
     "(descrizioni, extra, ecc.). La barra gialla/rossa indica il limite.\n"
     "Imposta 0 per disattivare la barra.",
     "Maximum characters per line in MUD texts\n"
     "(descriptions, extras, etc.). The yellow/red bar shows the limit.\n"
     "Set 0 to disable the ruler."},

    {"color.legend_title", "Legenda colori MUD", "MUD color legend"},
    {"color.insert_title", "Inserisci codice colore", "Insert color code"},
    {"color.legend_intro",
     "Codici colore Nebbie ($cXXXX o $$cXXXX). Di default i codici sono nascosti e si "
     "vede solo il testo colorato; attiva \"Mostra codici colore\" nel menu Colori per "
     "vedere anche le stringhe $cXXXX.",
     "Nebbie color codes ($cXXXX or $$cXXXX). By default codes are hidden and you only "
     "see colored text; enable \"Show color codes\" in the Colors menu to also see "
     "the $cXXXX strings."},
    {"color.insert_intro",
     "Scegli un colore standard da inserire alla posizione del cursore. "
     "Viene inserito come $cXXXX (puoi usare $$cXXXX manualmente con i codici visibili).",
     "Pick a standard color to insert at the cursor. "
     "It is inserted as $cXXXX (you can type $$cXXXX manually with codes visible)."},
    {"color.advanced",
     "Avanzate: cifre modificatore/grassetto non nulle (es. $$c0109). "
     "Il server accetta combinazioni oltre la tabella standard.",
     "Advanced: non-zero modifier/bold digits (e.g. $$c0109). "
     "The server accepts combinations beyond the standard table."},

    {"branding.window_title", "Izanagi (Nebbie Arcane)", "Izanagi (Nebbie Arcane)"},
    {"branding.about_title", "Izanagi", "Izanagi"},
    {"branding.about_body",
     "Izanagi — editor di aree per Nebbie Arcane\n"
     "Rifacimento cross-platform ispirato a Izanagi di Lavinio Cerquetti.\n"
     "Formato file allineato al server Nebbie Arcane (db.cpp).\n"
     "Compilabile su Windows, macOS e Linux (Qt 6 / C++17).",
     "Izanagi — area editor for Nebbie Arcane\n"
     "Cross-platform rewrite inspired by Lavinio Cerquetti's Izanagi.\n"
     "File format aligned with the Nebbie Arcane server (db.cpp).\n"
     "Builds on Windows, macOS and Linux (Qt 6 / C++17)."},
};

const TranslationEntry* findEntry(const char* key) {
  for(const auto& entry : kTranslations) {
    if(std::strcmp(entry.key, key) == 0) {
      return &entry;
    }
  }
  return nullptr;
}

}  // namespace

AppLanguage currentAppLanguage() {
  return g_language;
}

void setAppLanguage(AppLanguage language) {
  g_language = language;
}

void loadSavedAppLanguage() {
  QSettings settings(QStringLiteral("NebbieArcane"), QStringLiteral("Izanagi"));
  g_language = parseLanguageCode(settings.value(QStringLiteral("ui/language"), QStringLiteral("it")).toString());
}

void saveAppLanguage() {
  QSettings settings(QStringLiteral("NebbieArcane"), QStringLiteral("Izanagi"));
  settings.setValue(QStringLiteral("ui/language"), languageCode(g_language));
}

AppLanguage parseLanguageCode(const QString& code) {
  if(code.compare(QStringLiteral("en"), Qt::CaseInsensitive) == 0 ||
     code.startsWith(QStringLiteral("en"), Qt::CaseInsensitive)) {
    return AppLanguage::English;
  }
  return AppLanguage::Italian;
}

QString languageCode(AppLanguage language) {
  switch(language) {
    case AppLanguage::English:
      return QStringLiteral("en");
    case AppLanguage::Italian:
    default:
      return QStringLiteral("it");
  }
}

QString appTr(const char* key) {
  const TranslationEntry* entry = findEntry(key);
  if(entry == nullptr) {
    return QString::fromUtf8(key);
  }
  return g_language == AppLanguage::English ? QString::fromUtf8(entry->english)
                                            : QString::fromUtf8(entry->italian);
}

QString appTr(const char* key, const QString& arg1) {
  return appTr(key).arg(arg1);
}

QString appTr(const char* key, const QString& arg1, const QString& arg2) {
  return appTr(key).arg(arg1, arg2);
}

QString appTr(const char* key, const QString& arg1, const QString& arg2, const QString& arg3) {
  return appTr(key).arg(arg1, arg2, arg3);
}

QString izanagiWindowTitle() {
  return appTr("branding.window_title");
}

QString izanagiAboutText() {
  return appTr("branding.about_body") + QStringLiteral("\n\n") + applicationVersionLabel();
}

QString githubReleaseRepo() {
  return QStringLiteral("NebbieArcane/izanagi");
}

QString applicationVersionLabel() {
  QString version = QStringLiteral(NEBBIE_VERSION);
  if(QStringLiteral(NEBBIE_GIT_SHA) != QStringLiteral("dev")) {
    version += QStringLiteral(" (") + QStringLiteral(NEBBIE_GIT_SHA) + QLatin1Char(')');
  }
  return version;
}
