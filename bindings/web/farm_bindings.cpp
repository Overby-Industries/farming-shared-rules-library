// The browser's door to the farm rules: a JavaScript class "Bay" and a few functions, made with Emscripten's embind. It offers what the
// Godot games get from their FarmBay (their src/farm_bay.cpp), with camelCase names. Results come back as plain JavaScript objects; the
// TypeScript types that describe them live in the web game. scripts/build-wasm.sh compiles this to WebAssembly.
//
// A bay linked to another (a second dome of a settlement) keeps feeding that bay's colony only while it exists: if the first bay is
// deleted, the link is dropped before the next step.

#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>

#include "bay.hpp"

namespace {

using aevoria::farm::Bay;
using aevoria::farm::Bed;
using aevoria::farm::Difficulty;
using aevoria::farm::EventType;
using aevoria::farm::Kind;
using aevoria::farm::Outcome;
using aevoria::farm::Plant;
using aevoria::farm::Species;
using aevoria::farm::Stage;
using emscripten::val;

const char* kind_name(Kind k) {
    switch (k) {
        case Kind::Leafy: return "leafy";
        case Kind::Root: return "root";
        case Kind::Tuber: return "tuber";
        case Kind::Fruiting: return "fruiting";
        case Kind::Stalk: return "stalk";
        case Kind::Legume: return "legume";
    }
    return "leafy";
}

const char* outcome_name(Outcome o) {
    switch (o) {
        case Outcome::Running: return "running";
        case Outcome::Success: return "success";
        case Outcome::Evacuated: return "evacuated";
        case Outcome::EvacuatedWithLosses: return "evacuatedWithLosses";
        case Outcome::Extinct: return "extinct";
        case Outcome::Terraformed: return "terraformed";
    }
    return "running";
}

const char* event_name(EventType t) {
    switch (t) {
        case EventType::StageChanged: return "stageChanged";
        case EventType::PlantDied: return "plantDied";
        case EventType::DayChanged: return "dayChanged";
        case EventType::ColonyOutcome: return "colonyOutcome";
        case EventType::ColonyArrival: return "colonyArrival";
        case EventType::ColonyEstablished: return "colonyEstablished";
        case EventType::TerraformStage: return "terraformStage";
    }
    return "stageChanged";
}

std::string stage_name(int stage) {
    switch (static_cast<Stage>(stage)) {
        case Stage::Empty: return "Empty";
        case Stage::Seed: return "Seed";
        case Stage::Sprout: return "Sprout";
        case Stage::Vegetative: return "Growing";
        case Stage::Flowering: return "Flowering";
        case Stage::Fruiting: return "Fruiting";
        case Stage::Ready: return "Ready";
        case Stage::Overripe: return "Overripe";
        case Stage::Dead: return "Dead";
    }
    return "Unknown";
}

Difficulty difficulty_from(int d) { return static_cast<Difficulty>(std::clamp(d, 0, 2)); }

val text(std::string_view s) { return val(std::string(s)); }

class WebBay {
public:
    explicit WebBay(int seed) : bay_(static_cast<std::uint64_t>(seed)), id_(next_id()) { live()[id_] = this; }
    ~WebBay() { live().erase(id_); }
    WebBay(const WebBay&) = delete;
    WebBay& operator=(const WebBay&) = delete;

    int addBed(int rows, int cols, double area_m2) { return bay_.add_bed(rows, cols, area_m2); }
    int bedCount() const { return bay_.bed_count(); }

    val bedInfo(int bed) const {
        if (bed < 0 || bed >= bay_.bed_count()) return val::null();
        const Bed& b = bay_.bed(bed);
        val d = val::object();
        d.set("rows", b.rows);
        d.set("cols", b.cols);
        d.set("slots", b.slots());
        d.set("areaM2", b.area_m2);
        d.set("waterL", b.water_l);
        d.set("waterCapacityL", b.water_capacity_l);
        d.set("moisture", b.moisture());
        d.set("nutrient", b.nutrient);
        d.set("lightLevel", b.light_level);
        d.set("ppfd", bay_.bed_ppfd(bed));
        return d;
    }

    void setBedLightLevel(int bed, double level) {
        if (bed >= 0 && bed < bay_.bed_count()) bay_.bed(bed).light_level = std::clamp(level, 0.0, 1.0);
    }

    bool plant(int bed, int slot, const std::string& species_key) {
        const Species* sp = aevoria::farm::find_species(std::string_view(species_key));
        return sp != nullptr && bay_.plant(bed, slot, sp->id);
    }

    val harvest(int bed, int slot) {
        const auto h = bay_.harvest(bed, slot);
        if (!h) return val::null();
        val d = val::object();
        d.set("species", text(aevoria::farm::kSpecies[static_cast<std::size_t>(h->species)].key));
        d.set("kg", h->kg);
        d.set("quality", h->quality);
        d.set("stage", static_cast<int>(h->stage));
        return d;
    }

    bool remove(int bed, int slot) { return bay_.remove(bed, slot); }
    double irrigate(int bed, double liters) { return bay_.irrigate(bed, liters); }
    double feed(int bed, double units) { return bay_.feed(bed, units); }

    // null for an empty (or bad) slot
    val plantAt(int bed, int slot) const {
        if (!bay_.valid(bed, slot)) return val::null();
        const Plant& p = bay_.plant_at(bed, slot);
        const Species* sp = aevoria::farm::find_species(p.species);
        if (sp == nullptr) return val::null();
        val d = val::object();
        d.set("species", text(sp->key));
        d.set("name", text(sp->name));
        d.set("stage", static_cast<int>(p.stage));
        d.set("stageName", stage_name(static_cast<int>(p.stage)));
        d.set("progress", p.progress);
        d.set("health", p.health);
        d.set("quality", p.quality());
        d.set("ageDays", p.age_hours / 24.0);
        d.set("ready", p.stage == Stage::Ready || p.stage == Stage::Overripe);
        d.set("visualSeed", static_cast<double>(p.visual_seed));
        return d;
    }

    val status() const {
        const aevoria::farm::Settings& s = bay_.settings;
        val d = val::object();
        d.set("day", bay_.day);
        d.set("clockH", bay_.clock_h);
        d.set("lightsOn", bay_.lights_on());
        d.set("sunPpfd", bay_.sun_ppfd());
        d.set("tempC", bay_.temp_c());
        d.set("tankL", bay_.tank_l);
        d.set("tankCapacityL", bay_.tank_capacity_l);
        d.set("nutrientStock", bay_.nutrient_stock);
        d.set("energyKwh", bay_.energy_wh / 1000.0);
        d.set("waterLostL", bay_.water_lost_l);
        d.set("harvestedKg", bay_.harvested_kg);
        val by_species = val::object();
        for (std::size_t i = 0; i < aevoria::farm::kSpecies.size(); ++i)
            by_species.set(std::string(aevoria::farm::kSpecies[i].key), bay_.harvested_by_species[i]);
        d.set("harvestedBySpecies", by_species);
        d.set("powerDemandW", bay_.power_demand_w());
        d.set("powerBudgetW", s.power_budget_w);
        d.set("powerScale", bay_.power_scale());
        d.set("autoIrrigate", s.auto_irrigate);
        d.set("shade", s.shade);
        d.set("dustTau", s.dust_tau);
        d.set("sunPeakPpfd", s.sun_peak_ppfd);
        return d;
    }

    // The same setting names as the Godot games. Returns false for a name it does not know.
    bool setSetting(const std::string& key, double v) {
        aevoria::farm::Settings& s = bay_.settings;
        if (key == "temp_c") s.temp_c = v;
        else if (key == "temp_swing_c") s.temp_swing_c = v;
        else if (key == "light_on_hour") s.light_on_hour = v;
        else if (key == "light_off_hour") s.light_off_hour = v;
        else if (key == "led_w_per_bed") s.led_w_per_bed = v;
        else if (key == "led_umol_per_joule") s.led_umol_per_joule = v;
        else if (key == "led_optical_efficiency") s.led_optical_efficiency = v;
        else if (key == "power_budget_w") s.power_budget_w = v;
        else if (key == "sun_peak_ppfd") s.sun_peak_ppfd = v;
        else if (key == "dust_tau") s.dust_tau = v;
        else if (key == "shade") s.shade = std::clamp(v, 0.0, 1.0);
        else if (key == "reclaim_fraction") s.reclaim_fraction = std::clamp(v, 0.0, 1.0);
        else if (key == "tank_resupply_l_day") s.tank_resupply_l_day = std::max(0.0, v);
        else if (key == "auto_irrigate") s.auto_irrigate = v != 0.0;
        else if (key == "tank_l") bay_.tank_l = std::clamp(v, 0.0, bay_.tank_capacity_l);
        else if (key == "tank_capacity_l") bay_.tank_capacity_l = std::max(0.0, v);
        else if (key == "nutrient_stock") bay_.nutrient_stock = std::max(0.0, v);
        else return false;
        return true;
    }

    void startColony(int difficulty, double demand_scale, double reserve_scale) {
        bay_.start_colony(difficulty_from(difficulty), demand_scale, reserve_scale);
    }
    void stopColony() { bay_.stop_colony(); }
    void setupSettlement(int max_units, bool terraforming, int open_air_bonus) {
        bay_.setup_settlement(std::clamp(max_units, 1, 16), terraforming, std::max(0, open_air_bonus));
    }

    void linkColony(WebBay& primary) {
        if (&primary == this) {
            unlinkColony();
            return;
        }
        bay_.link_colony(primary.bay_);
        primary_id_ = primary.id_;
    }
    void unlinkColony() {
        bay_.unlink_colony();
        primary_id_ = 0;
    }
    bool colonyAddUnit() { check_link(); return bay_.active_colony().add_unit(); }
    void setColonyGrowth(bool on) { check_link(); bay_.active_colony().set_growth(on); }
    // End an established run as a success. Returns the outcome (0 if nothing ended).
    int colonyFinishEstablished() { check_link(); return static_cast<int>(bay_.active_colony().finish_established()); }

    val colony() const {
        const aevoria::farm::Colony& c = bay_.colony;
        val d = val::object();
        d.set("started", c.started());
        d.set("running", c.running());
        d.set("outcome", static_cast<int>(c.outcome()));
        d.set("outcomeName", std::string(outcome_name(c.outcome())));
        if (!c.started()) return d;
        const aevoria::farm::ColonyRules& r = c.rules();
        d.set("difficulty", static_cast<int>(c.difficulty()));
        d.set("difficultyName", std::string(r.name));
        d.set("crew", r.crew);
        d.set("population", c.population());
        d.set("housing", c.housing());
        d.set("units", c.units());
        d.set("maxUnits", c.max_units());
        d.set("plenty", c.plenty());
        d.set("surplusRatio", c.surplus_ratio());
        d.set("crowded", c.crowded());
        d.set("expansionReady", c.expansion_ready());
        d.set("growthProgress", c.growth_progress());
        d.set("growthEnabled", c.growth_enabled());
        d.set("arrivalsTotal", c.arrivals_total());
        d.set("established", c.established());
        d.set("survivors", c.survivors());
        d.set("day", c.day());
        d.set("goalDays", r.goal_days);
        d.set("graceDays", r.grace_days);
        d.set("needKcalDay", c.need_kcal_day());
        d.set("stockKcal", c.stock_kcal());
        d.set("reserveDays", c.reserve_days());
        d.set("starving", c.starving());
        d.set("hungerDays", c.hunger_days());
        d.set("hungryDaysTotal", c.hungry_days_total());
        d.set("harvestedKcal", c.harvested_kcal());
        d.set("eatenKcal", c.eaten_kcal());
        d.set("cropsGrown", c.crops_grown());
        d.set("plantsLost", c.plants_lost());
        // the diet: what the farm has grown, as a menu (core/colony.hpp). Per food group, keyed like groupList(): its share of the energy
        // grown, and how much of the share it is asked for that it makes (0 to 1).
        val shares = val::object();
        val credits = val::object();
        for (std::size_t g = 0; g < aevoria::farm::kGroups.size(); ++g) {
            const auto group = static_cast<aevoria::farm::Group>(g);
            const std::string key(aevoria::farm::kGroups[g].key);
            shares.set(key, c.group_share(group));
            credits.set(key, c.group_credit(group));
        }
        d.set("dietShares", shares);
        d.set("dietCredits", credits);
        d.set("groupsMet", c.groups_met());
        d.set("plateCredit", c.plate_credit());
        d.set("proteinPer1000Kcal", c.protein_per_1000_kcal());
        d.set("proteinCredit", c.protein_credit());
        const aevoria::farm::ScoreBreakdown b = c.score();
        val parts = val::object();
        parts.set("days", b.days);
        parts.set("food", b.food);
        parts.set("variety", b.variety);
        parts.set("balance", b.balance);
        parts.set("protein", b.protein);
        parts.set("reserve", b.reserve);
        parts.set("lost", b.lost);
        parts.set("hunger", b.hunger);
        parts.set("growth", b.growth);
        parts.set("expansion", b.expansion);
        parts.set("bonus", b.bonus);
        parts.set("multiplier", b.multiplier);
        parts.set("total", static_cast<double>(b.total));
        d.set("score", static_cast<double>(b.total));
        d.set("scoreParts", parts);
        return d;
    }

    val terraform() {
        check_link();
        const aevoria::farm::Terraform& t = bay_.active_terraform();
        val d = val::object();
        d.set("enabled", t.enabled());
        d.set("progress", t.progress());
        d.set("stage", t.stage());
        d.set("bestStage", t.best_stage());
        d.set("complete", t.complete());
        d.set("leafArea", t.leaf_area_m2());
        d.set("equilibrium", t.equilibrium());
        val stages = val::array();
        for (double v : aevoria::farm::kTerraformStages) stages.call<void>("push", v);
        d.set("stages", stages);
        return d;
    }

    void advance(double hours) {
        check_link();
        bay_.advance(hours);
    }

    // Everything that happened since the last call, oldest first: {type, bed, slot, value}.
    val takeEvents() {
        val out = val::array();
        for (const aevoria::farm::Event& e : bay_.take_events()) {
            val d = val::object();
            d.set("type", std::string(event_name(e.type)));
            d.set("bed", e.bed);
            d.set("slot", e.slot);
            d.set("value", e.value);
            out.call<void>("push", d);
        }
        return out;
    }

private:
    static std::uint32_t next_id() {
        static std::uint32_t id = 0;
        return ++id;
    }
    static std::map<std::uint32_t, WebBay*>& live() {
        static std::map<std::uint32_t, WebBay*> bays;
        return bays;
    }
    // The bay this one feeds may have been deleted by the page: then it feeds nothing.
    void check_link() {
        if (primary_id_ != 0 && live().count(primary_id_) == 0) unlinkColony();
    }

    Bay bay_;
    std::uint32_t id_;
    std::uint32_t primary_id_ = 0;
};

val species_list() {
    val out = val::array();
    for (const Species& s : aevoria::farm::kSpecies) {
        val d = val::object();
        d.set("id", s.id);
        d.set("key", text(s.key));
        d.set("name", text(s.name));
        d.set("kind", std::string(kind_name(s.kind)));
        d.set("group", text(aevoria::farm::group_info(s.group).key));
        d.set("daysToMature", s.days_to_mature);
        d.set("ppfdOpt", s.ppfd_opt);
        d.set("ppfdMax", s.ppfd_max);
        d.set("yieldKg", s.yield_kg);
        d.set("flowerStart", s.flower_start);
        d.set("fruitStart", s.fruit_start);
        d.set("kcalPerKg", s.kcal_per_kg);
        d.set("proteinPerKg", s.protein_g_per_kg);
        out.call<void>("push", d);
    }
    return out;
}

// The food groups the pickers sort the crops into, in the order they are shown: {key, name, label}.
val group_list() {
    val out = val::array();
    for (const aevoria::farm::GroupInfo& g : aevoria::farm::kGroups) {
        val d = val::object();
        d.set("key", text(g.key));
        d.set("name", text(g.name));
        d.set("label", text(g.label));
        out.call<void>("push", d);
    }
    return out;
}

val difficulty_rules(int difficulty) {
    const aevoria::farm::ColonyRules& r = aevoria::farm::colony_rules(difficulty_from(difficulty));
    val d = val::object();
    d.set("difficulty", std::clamp(difficulty, 0, 2));
    d.set("name", std::string(r.name));
    d.set("crew", r.crew);
    d.set("needKcalDay", r.need_kcal_day);
    d.set("startReserveDays", r.start_reserve_days);
    d.set("graceDays", r.grace_days);
    d.set("goalDays", r.goal_days);
    d.set("evacuationShare", r.evacuation_share);
    d.set("scoreMultiplier", r.score_multiplier);
    return d;
}

// The design values of the diet score (core/colony.hpp), so that a screen can say what is asked of the farm without repeating the numbers.
val diet_rules() {
    val d = val::object();
    d.set("balanceBonus", aevoria::farm::kDietBalanceBonus);
    d.set("proteinBonus", aevoria::farm::kDietProteinBonus);
    d.set("proteinFloor", aevoria::farm::kProteinFloorG);
    d.set("proteinTarget", aevoria::farm::kProteinTargetG);
    d.set("proteinMinKcalPerKg", aevoria::farm::kProteinMinKcalPerKg);
    d.set("varietyMaxCrops", aevoria::farm::kMaxVarietyCrops);
    d.set("pointsPerCrop", aevoria::farm::kPointsPerCrop);
    val share = val::object();             // the share of the energy grown that each food group is asked for, keyed like groupList()
    for (std::size_t g = 0; g < aevoria::farm::kGroups.size(); ++g) share.set(std::string(aevoria::farm::kGroups[g].key), aevoria::farm::kGroupShare[g]);
    d.set("groupShare", share);
    return d;
}

val expansion_rules() {
    val d = val::object();
    d.set("plentyReserveDays", aevoria::farm::kPlentyReserveDays);
    d.set("growthIntervalDays", aevoria::farm::kGrowthIntervalDays);
    d.set("housingFactor", aevoria::farm::kHousingFactor);
    d.set("maxUnits", aevoria::farm::kMaxUnits);
    d.set("expandMinReserveDays", aevoria::farm::kExpandMinReserveDays);
    d.set("expandMinHarvestDays", aevoria::farm::kExpandMinHarvestDays);
    d.set("expansionCostDays", aevoria::farm::kExpansionCostDays);
    d.set("surplusFactor", aevoria::farm::kSurplusFactor);
    d.set("surplusWindowDays", aevoria::farm::kSurplusWindowDays);
    d.set("plentyMinAgeDays", aevoria::farm::kPlentyMinAgeDays);
    return d;
}

}  // namespace

EMSCRIPTEN_BINDINGS(farm_rules) {
    emscripten::class_<WebBay>("Bay")
        .constructor<int>()
        .function("addBed", &WebBay::addBed)
        .function("bedCount", &WebBay::bedCount)
        .function("bedInfo", &WebBay::bedInfo)
        .function("setBedLightLevel", &WebBay::setBedLightLevel)
        .function("plant", &WebBay::plant)
        .function("harvest", &WebBay::harvest)
        .function("remove", &WebBay::remove)
        .function("irrigate", &WebBay::irrigate)
        .function("feed", &WebBay::feed)
        .function("plantAt", &WebBay::plantAt)
        .function("status", &WebBay::status)
        .function("setSetting", &WebBay::setSetting)
        .function("startColony", &WebBay::startColony)
        .function("stopColony", &WebBay::stopColony)
        .function("setupSettlement", &WebBay::setupSettlement)
        .function("linkColony", &WebBay::linkColony)
        .function("unlinkColony", &WebBay::unlinkColony)
        .function("colonyAddUnit", &WebBay::colonyAddUnit)
        .function("setColonyGrowth", &WebBay::setColonyGrowth)
        .function("colonyFinishEstablished", &WebBay::colonyFinishEstablished)
        .function("colony", &WebBay::colony)
        .function("terraform", &WebBay::terraform)
        .function("advance", &WebBay::advance)
        .function("takeEvents", &WebBay::takeEvents);
    emscripten::function("speciesList", &species_list);
    emscripten::function("groupList", &group_list);
    emscripten::function("difficultyRules", &difficulty_rules);
    emscripten::function("expansionRules", &expansion_rules);
    emscripten::function("dietRules", &diet_rules);
    emscripten::function("stageName", &stage_name);
}
