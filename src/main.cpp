#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include "Runs.hpp"

using namespace geode::prelude;

class $modify(RunLogPlayLayer, PlayLayer) {
    struct Fields {
        std::string key;
        CCLabelBMFont* overlay = nullptr;
        int start = 0;
        bool recording = false; // true while the current attempt is not saved yet
        bool gold = false;
        ccColor3B percentColor = { 255, 255, 255 };
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        // Editor levels have no ID, so use their name instead.
        int id = level->m_levelID.value();
        m_fields->key = id > 0
            ? fmt::format("level-{}", id)
            : fmt::format("local-{}", std::string(level->m_levelName));

        auto mod = Mod::get();
        auto color = mod->getSettingValue<ccColor4B>("text-color");
        auto size = CCDirector::get()->getWinSize();
        float x = static_cast<float>(mod->getSettingValue<double>("pos-x")) / 100.f;
        float y = static_cast<float>(mod->getSettingValue<double>("pos-y")) / 100.f;

        auto label = CCLabelBMFont::create("", "bigFont.fnt");
        label->setScale(.35f);
        label->setColor({ color.r, color.g, color.b });
        label->setOpacity(color.a);
        label->setAnchorPoint({ x, y }); // keeps the text on screen at 0% and 100%
        label->setPosition({ size.width * x, size.height * y });
        label->setID("overlay"_spr);
        this->addChild(label, 1000);
        m_fields->overlay = label;

        if (m_percentageLabel) m_fields->percentColor = m_percentageLabel->getColor();
        this->refreshOverlay();
        return true;
    }

    // Practice and platformer attempts are not runs.
    bool tracks() {
        return !m_isPracticeMode && !m_isPlatformer;
    }

    void finishRun(int end) {
        if (!m_fields->recording) return;
        m_fields->recording = false;
        if (!this->tracks()) return;
        runs::add(m_fields->key, { m_fields->start, std::min(end, 100) });
        this->refreshOverlay();
    }

    void refreshOverlay() {
        if (!m_fields->overlay) return;
        bool whole = Mod::get()->getSettingValue<bool>("whole-level");
        auto limit = Mod::get()->getSettingValue<int64_t>("runs-to-show");

        std::string text = whole
            ? "Best runs"
            : fmt::format("Best from {}%", m_fields->start);
        int shown = 0;
        for (auto const& run : runs::get(m_fields->key)) {
            if (!whole && run.start != m_fields->start) continue;
            text += fmt::format("\n{}% - {}%", run.start, run.end);
            if (++shown >= limit) break;
        }
        m_fields->overlay->setString(text.c_str());
        m_fields->overlay->setVisible(this->tracks());
    }

    void resetLevel() {
        // Restarting from the pause menu also ends the attempt.
        if (m_fields->recording) this->finishRun(this->getCurrentPercentInt());

        PlayLayer::resetLevel();

        m_fields->start = this->getCurrentPercentInt();
        m_fields->recording = true;
        this->refreshOverlay();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        int percent = this->getCurrentPercentInt();
        PlayLayer::destroyPlayer(player, object);
        // Ignores hits that do not kill (noclip, the game's anticheat spike).
        if (player && player->m_isDead) this->finishRun(percent);
    }

    void levelComplete() {
        this->finishRun(100);
        PlayLayer::levelComplete();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_percentageLabel) return;

        bool gold = false;
        if (m_fields->recording && this->tracks() && Mod::get()->getSettingValue<bool>("gold-on-best")) {
            bool whole = Mod::get()->getSettingValue<bool>("whole-level");
            int length = this->getCurrentPercentInt() - m_fields->start;
            int best = 0;
            for (auto const& run : runs::get(m_fields->key)) {
                if (whole || run.start == m_fields->start) best = std::max(best, run.length());
            }
            gold = best > 0 && length > best;
        }

        if (gold != m_fields->gold) {
            m_fields->gold = gold;
            m_percentageLabel->setColor(gold ? ccColor3B{ 255, 200, 0 } : m_fields->percentColor);
        }
    }

    void onQuit() {
        if (runs::resetMode() == "Leaving Level") runs::memory().erase(m_fields->key);
        m_fields->recording = false;
        PlayLayer::onQuit();
    }
};
