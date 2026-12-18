#include "eleutheria/special_proc_catalog.hpp"

#include <algorithm>
#include <cctype>

namespace eleutheria {
namespace {

std::string lower_copy(std::string_view text) {
  std::string out(text);
  for(char& c : out) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

}  // namespace

const std::vector<SpecialProcEntry>& embedded_special_procs() {
  static const std::vector<SpecialProcEntry> kEntries = {
      {"AbbarachDragon", SpecialProcKind::Mob},
      {"AbyssGateKeeper", SpecialProcKind::Mob},
      {"acid_monster", SpecialProcKind::Mob},
      {"AffectSlotRemover", SpecialProcKind::Mob},
      {"AGGRESSIVE", SpecialProcKind::Mob},
      {"andy_wilcox", SpecialProcKind::Mob},
      {"Ankheg", SpecialProcKind::Mob},
      {"archer_instructor", SpecialProcKind::Mob},
      {"Arkhat", SpecialProcKind::Mob},
      {"AssignQuest", SpecialProcKind::Mob},
      {"astral_portal", SpecialProcKind::Mob},
      {"Atropal", SpecialProcKind::Mob},
      {"attack_rats", SpecialProcKind::Mob},
      {"avatar_celestian", SpecialProcKind::Mob},
      {"baby_bear", SpecialProcKind::Mob},
      {"bambola", SpecialProcKind::Mob},
      {"banana", SpecialProcKind::Mob},
      {"bank", SpecialProcKind::Room},
      {"banshee", SpecialProcKind::Mob},
      {"banshee_lorelai", SpecialProcKind::Mob},
      {"barbarian_guildmaster", SpecialProcKind::Mob},
      {"behir", SpecialProcKind::Mob},
      {"Beholder", SpecialProcKind::Mob},
      {"BerserkerItem", SpecialProcKind::Obj},
      {"BiosKaiThanatos", SpecialProcKind::Mob},
      {"blink", SpecialProcKind::Mob},
      {"BlockAlign", SpecialProcKind::Room},
      {"BlockWay", SpecialProcKind::Room},
      {"board", SpecialProcKind::Obj},
      {"Boris_Ivanhoe", SpecialProcKind::Mob},
      {"BossKill", SpecialProcKind::Mob},
      {"BreathWeapon", SpecialProcKind::Mob},
      {"camino", SpecialProcKind::Mob},
      {"CapannaVillaggio", SpecialProcKind::Room},
      {"Capo_Fucina", SpecialProcKind::Mob},
      {"CaravanGuildGuard", SpecialProcKind::Mob},
      {"CarrionCrawler", SpecialProcKind::Mob},
      {"ChangeDam", SpecialProcKind::Mob},
      {"chess_game", SpecialProcKind::Mob},
      {"ChurchBell", SpecialProcKind::Room},
      {"ClericBot", SpecialProcKind::Mob},
      {"ClericGuildMaster", SpecialProcKind::Mob},
      {"Cockatrice", SpecialProcKind::Mob},
      {"coldcaster", SpecialProcKind::Mob},
      {"ColloSerpente", SpecialProcKind::Room},
      {"creceptionist", SpecialProcKind::Mob},
      {"creeping_death", SpecialProcKind::Mob},
      {"death_knight", SpecialProcKind::Mob},
      {"delivery_beast", SpecialProcKind::Mob},
      {"delivery_elf", SpecialProcKind::Mob},
      {"Demon", SpecialProcKind::Mob},
      {"DemonTeacher", SpecialProcKind::Mob},
      {"determine_teacher", SpecialProcKind::Mob},
      {"Devil", SpecialProcKind::Mob},
      {"DogCatcher", SpecialProcKind::Mob},
      {"Donation", SpecialProcKind::Room},
      {"DragonHunterLeader", SpecialProcKind::Mob},
      {"Drow", SpecialProcKind::Mob},
      {"druid_challenge_prep_room", SpecialProcKind::Room},
      {"druid_challenge_room", SpecialProcKind::Room},
      {"druid_protector", SpecialProcKind::Mob},
      {"DruidChallenger", SpecialProcKind::Mob},
      {"DruidGuildMaster", SpecialProcKind::Mob},
      {"dump", SpecialProcKind::Room},
      {"DwarvenMiners", SpecialProcKind::Mob},
      {"EditAffectBroker", SpecialProcKind::Mob},
      {"EditMaster", SpecialProcKind::Mob},
      {"enter_obj", SpecialProcKind::Obj},
      {"equilibrium_teacher", SpecialProcKind::Mob},
      {"eric_johnson", SpecialProcKind::Mob},
      {"Esattore", SpecialProcKind::Mob},
      {"EvilBlade", SpecialProcKind::Obj},
      {"fido", SpecialProcKind::Mob},
      {"fighter_mage", SpecialProcKind::Mob},
      {"FireBreather", SpecialProcKind::Mob},
      {"flame", SpecialProcKind::Mob},
      {"ForceMobToAction", SpecialProcKind::Mob},
      {"forge_teacher", SpecialProcKind::Mob},
      {"Fountain", SpecialProcKind::Room},
      {"Garebeth", SpecialProcKind::Mob},
      {"geyser", SpecialProcKind::Mob},
      {"ghost", SpecialProcKind::Mob},
      {"ghostsoldier", SpecialProcKind::Mob},
      {"ghoul", SpecialProcKind::Mob},
      {"goblin_sentry", SpecialProcKind::Mob},
      {"golgar", SpecialProcKind::Mob},
      {"gonhag_block", SpecialProcKind::Room},
      {"gonhag_chain", SpecialProcKind::Room},
      {"GoodBlade", SpecialProcKind::Obj},
      {"green_slime", SpecialProcKind::Mob},
      {"guardian", SpecialProcKind::Mob},
      {"guild_guard", SpecialProcKind::Mob},
      {"hit_sucker", SpecialProcKind::Mob},
      {"House", SpecialProcKind::Room},
      {"hunter", SpecialProcKind::Mob},
      {"HuntingMercenary", SpecialProcKind::Mob},
      {"Incastonatore", SpecialProcKind::Mob},
      {"Interact", SpecialProcKind::Mob},
      {"ItemGiven", SpecialProcKind::Mob},
      {"ItemPut", SpecialProcKind::Obj},
      {"jabberwocky", SpecialProcKind::Mob},
      {"janitor", SpecialProcKind::Mob},
      {"jive_box", SpecialProcKind::Obj},
      {"jugglernaut", SpecialProcKind::Mob},
      {"Keftab", SpecialProcKind::Mob},
      {"key_one_use", SpecialProcKind::Obj},
      {"keystone", SpecialProcKind::Mob},
      {"LadroOfferte", SpecialProcKind::Mob},
      {"lattimore", SpecialProcKind::Mob},
      {"LegionariV", SpecialProcKind::Mob},
      {"LibroEroi", SpecialProcKind::Obj},
      {"lich_church", SpecialProcKind::Mob},
      {"LightningBreather", SpecialProcKind::Mob},
      {"Lizardman", SpecialProcKind::Mob},
      {"lizardman_shaman", SpecialProcKind::Mob},
      {"loremaster", SpecialProcKind::Mob},
      {"mad_cyrus", SpecialProcKind::Mob},
      {"mad_gertruda", SpecialProcKind::Mob},
      {"mage_specialist_guildmaster", SpecialProcKind::Mob},
      {"MageGuildMaster", SpecialProcKind::Mob},
      {"Magic_Fountain", SpecialProcKind::Room},
      {"mayor", SpecialProcKind::Mob},
      {"medusa", SpecialProcKind::Mob},
      {"MidgaardCityguard", SpecialProcKind::Mob},
      {"miner_teacher", SpecialProcKind::Mob},
      {"MobBlockAlign", SpecialProcKind::Mob},
      {"MobBlockWay", SpecialProcKind::Mob},
      {"MobCaccia", SpecialProcKind::Mob},
      {"MobIdent", SpecialProcKind::Mob},
      {"MobKillInRoom", SpecialProcKind::Room},
      {"MobSalvataggio", SpecialProcKind::Mob},
      {"ModHit", SpecialProcKind::Obj},
      {"monk_challenge_prep_room", SpecialProcKind::Room},
      {"monk_challenge_room", SpecialProcKind::Room},
      {"monk_master", SpecialProcKind::Mob},
      {"MonkChallenger", SpecialProcKind::Mob},
      {"MordGuard", SpecialProcKind::Mob},
      {"MordGuildGuard", SpecialProcKind::Mob},
      {"Moribondo", SpecialProcKind::Mob},
      {"msg_obj", SpecialProcKind::Obj},
      {"NeutralBlade", SpecialProcKind::Obj},
      {"NewThalosGuildGuard", SpecialProcKind::Mob},
      {"NewThalosMayor", SpecialProcKind::Mob},
      {"Nightmare", SpecialProcKind::Mob},
      {"ninja_master", SpecialProcKind::Mob},
      {"nodrop", SpecialProcKind::Obj},
      {"NudgeNudge", SpecialProcKind::Mob},
      {"OlympianAttendant", SpecialProcKind::Mob},
      {"OlympianCourt", SpecialProcKind::Room},
      {"OlympianKey", SpecialProcKind::Obj},
      {"OlympianKeyDrop", SpecialProcKind::Mob},
      {"OlympianWanderer", SpecialProcKind::Mob},
      {"Orso_Bianco", SpecialProcKind::Mob},
      {"OverflowClaim", SpecialProcKind::Mob},
      {"PaladinGuildGuard", SpecialProcKind::Mob},
      {"PaladinGuildmaster", SpecialProcKind::Mob},
      {"paramedics", SpecialProcKind::Mob},
      {"pet_shops", SpecialProcKind::Room},
      {"PhaseBoss", SpecialProcKind::Mob},
      {"portal", SpecialProcKind::Obj},
      {"portale_ombra", SpecialProcKind::Room},
      {"PostMaster", SpecialProcKind::Mob},
      {"pray_for_items", SpecialProcKind::Room},
      {"PrimoAlbero", SpecialProcKind::Mob},
      {"PrisonGuard", SpecialProcKind::Mob},
      {"procarea_boss_exit", SpecialProcKind::Room},
      {"procarea_portal", SpecialProcKind::Room},
      {"procarea_t1_exit", SpecialProcKind::Room},
      {"procarea_t1_portal", SpecialProcKind::Room},
      {"procarea_treasure", SpecialProcKind::Room},
      {"PrydainGuard", SpecialProcKind::Mob},
      {"PsiGuildmaster", SpecialProcKind::Mob},
      {"puff", SpecialProcKind::Mob},
      {"Pungiglione", SpecialProcKind::Mob},
      {"Pungiglione_maggiore", SpecialProcKind::Mob},
      {"quest_item_shop", SpecialProcKind::Mob},
      {"ragno_intermittente", SpecialProcKind::Mob},
      {"Rakda", SpecialProcKind::Obj},
      {"Rampicante", SpecialProcKind::Room},
      {"RangerGuildmaster", SpecialProcKind::Mob},
      {"raven_iron_golem", SpecialProcKind::Mob},
      {"real_fox", SpecialProcKind::Mob},
      {"real_rabbit", SpecialProcKind::Mob},
      {"receptionist", SpecialProcKind::Mob},
      {"regenerator", SpecialProcKind::Mob},
      {"RentEditor", SpecialProcKind::Mob},
      {"RepairGuy", SpecialProcKind::Mob},
      {"replicant", SpecialProcKind::Mob},
      {"reward_giver", SpecialProcKind::Room},
      {"Ringwraith", SpecialProcKind::Mob},
      {"RustMonster", SpecialProcKind::Mob},
      {"sailor", SpecialProcKind::Mob},
      {"Samah", SpecialProcKind::Mob},
      {"scraps", SpecialProcKind::Obj},
      {"shadow", SpecialProcKind::Mob},
      {"shaman", SpecialProcKind::Mob},
      {"sisyphus", SpecialProcKind::Mob},
      {"Slavalis", SpecialProcKind::Mob},
      {"SlotMachine", SpecialProcKind::Obj},
      {"snake", SpecialProcKind::Mob},
      {"snake_avt", SpecialProcKind::Mob},
      {"snake_avt2", SpecialProcKind::Mob},
      {"snake_guardian", SpecialProcKind::Mob},
      {"snake_plus", SpecialProcKind::Mob},
      {"soap", SpecialProcKind::Obj},
      {"spGeneric", SpecialProcKind::Mob},
      {"SporeCloud", SpecialProcKind::Mob},
      {"SputoVelenoso", SpecialProcKind::Mob},
      {"stanislav_spirit", SpecialProcKind::Mob},
      {"StatMaster", SpecialProcKind::Mob},
      {"StatTeller", SpecialProcKind::Mob},
      {"StormGiant", SpecialProcKind::Mob},
      {"strahd_vampire", SpecialProcKind::Mob},
      {"strahd_zombie", SpecialProcKind::Mob},
      {"SultanGuard", SpecialProcKind::Mob},
      {"temple_labrynth_liar", SpecialProcKind::Mob},
      {"temple_labrynth_sentry", SpecialProcKind::Mob},
      {"ThiefGuildMaster", SpecialProcKind::Mob},
      {"thion_loader", SpecialProcKind::Obj},
      {"ThrowerMob", SpecialProcKind::Mob},
      {"timnus", SpecialProcKind::Mob},
      {"tormentor", SpecialProcKind::Mob},
      {"trap_obj", SpecialProcKind::Obj},
      {"trapper", SpecialProcKind::Mob},
      {"TreeThrowerMob", SpecialProcKind::Mob},
      {"trogcook", SpecialProcKind::Mob},
      {"troguard", SpecialProcKind::Mob},
      {"TrueDam", SpecialProcKind::Obj},
      {"Tsuchigumo", SpecialProcKind::Mob},
      {"Tyrannosaurus_swallower", SpecialProcKind::Mob},
      {"Tytan", SpecialProcKind::Mob},
      {"Uguik_Aurum", SpecialProcKind::Mob},
      {"Umag_Ulbar", SpecialProcKind::Mob},
      {"urna_nilmys", SpecialProcKind::Obj},
      {"Valik", SpecialProcKind::Mob},
      {"vampire", SpecialProcKind::Mob},
      {"Vampire_Summoner", SpecialProcKind::Mob},
      {"vault", SpecialProcKind::Room},
      {"village_woman", SpecialProcKind::Mob},
      {"virgin_sac", SpecialProcKind::Mob},
      {"WarriorGuildMaster", SpecialProcKind::Mob},
      {"web_slinger", SpecialProcKind::Mob},
      {"winger", SpecialProcKind::Mob},
      {"wraith", SpecialProcKind::Mob},
      {"XpMaster", SpecialProcKind::Mob},
      {"zombie_master", SpecialProcKind::Mob},
      {"zone_obj", SpecialProcKind::Obj},
  };
  return kEntries;
}

bool special_proc_names_equal(std::string_view left, std::string_view right) {
  return lower_copy(left) == lower_copy(right);
}

const SpecialProcEntry* find_embedded_special_proc(std::string_view name) {
  const std::string needle = lower_copy(name);
  for(const auto& entry : embedded_special_procs()) {
    if(lower_copy(entry.name) == needle) {
      return &entry;
    }
  }
  return nullptr;
}

bool is_known_special_proc(char assignment_kind, std::string_view name,
                           const std::vector<std::string>* extra_names) {
  (void)assignment_kind;
  if(name.empty()) {
    return false;
  }
  if(find_embedded_special_proc(name) != nullptr) {
    return true;
  }
  if(extra_names == nullptr) {
    return false;
  }
  for(const auto& extra : *extra_names) {
    if(special_proc_names_equal(extra, name)) {
      return true;
    }
  }
  return false;
}

bool special_proc_kind_mismatch(char assignment_kind, std::string_view name) {
  const SpecialProcEntry* entry = find_embedded_special_proc(name);
  if(entry == nullptr) {
    return false;
  }
  if(assignment_kind == 'M') {
    return entry->kind != SpecialProcKind::Mob;
  }
  if(assignment_kind == 'O') {
    return entry->kind != SpecialProcKind::Obj;
  }
  if(assignment_kind == 'R') {
    return entry->kind != SpecialProcKind::Room;
  }
  return false;
}

}  // namespace eleutheria
