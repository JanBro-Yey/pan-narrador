#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <cmath>
#include <random>
#include <string>
#include <vector>

using namespace geode::prelude;

static std::mt19937 rng{std::random_device{}()};

static std::string alAzar(std::vector<std::string> const& lista) {
    std::uniform_int_distribution<size_t> d(0, lista.size() - 1);
    return lista[d(rng)];
}

class Narrador : public CCNode {
    CCNode* m_pan = nullptr;
    CCLabelBMFont* m_texto = nullptr;
    CCLabelBMFont* m_contador = nullptr;

    static void punto(CCDrawNode* d, float x, float y, float r, ccColor4F c) {
        d->drawDot({x, y}, r, c);
    }

    bool init() override {
        if (!CCNode::init()) return false;
        auto win = CCDirector::get()->getWinSize();

        m_pan = CCNode::create();
        m_pan->setPosition({35.f, 40.f});
        auto d = CCDrawNode::create();
        ccColor4F corteza{.55f, .3f, .1f, 1.f};
        ccColor4F miga{.96f, .78f, .45f, 1.f};
        ccColor4F negro{0.f, 0.f, 0.f, 1.f};
        punto(d, -9.f, 8.f, 15.f, corteza);
        punto(d, 9.f, 8.f, 15.f, corteza);
        d->drawSegment({-9.f, -8.f}, {9.f, -8.f}, 14.f, corteza);
        punto(d, -8.f, 7.f, 12.f, miga);
        punto(d, 8.f, 7.f, 12.f, miga);
        d->drawSegment({-9.f, -7.f}, {9.f, -7.f}, 11.f, miga);
        punto(d, -7.f, 2.f, 3.f, negro);
        punto(d, 7.f, 2.f, 3.f, negro);
        d->drawSegment({-5.f, -8.f}, {5.f, -8.f}, 1.5f, negro);
        m_pan->addChild(d);
        this->addChild(m_pan);

        m_texto = CCLabelBMFont::create("", "bigFont.fnt");
        m_texto->setAnchorPoint({0.f, .5f});
        m_texto->setPosition({65.f, 50.f});
        this->addChild(m_texto);

        m_contador = CCLabelBMFont::create("Muertes: 0", "goldFont.fnt");
        m_contador->setAnchorPoint({0.f, .5f});
        m_contador->setScale(.4f);
        m_contador->setPosition({65.f, 25.f});
        m_contador->setOpacity(180);
        this->addChild(m_contador);
        return true;
    }

public:
    static Narrador* create() {
        auto ret = new Narrador();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void decir(std::string const& frase) {
        m_texto->setString(frase.c_str());
        float ancho = m_texto->getContentSize().width;
        float max = CCDirector::get()->getWinSize().width * .6f;
        m_texto->setScale(ancho * .45f > max ? max / ancho : .45f);
        m_texto->stopAllActions();
        m_texto->setOpacity(255);
        m_texto->runAction(CCSequence::create(
            CCDelayTime::create(2.5f), CCFadeOut::create(.5f), nullptr));
        m_pan->stopAllActions();
        m_pan->setPosition({35.f, 40.f});
        m_pan->runAction(CCJumpBy::create(.4f, {0.f, 0.f}, 18.f, 2));
    }

    void contar(int muertes) {
        m_contador->setString(fmt::format("Muertes: {}", muertes).c_str());
    }

    void fiesta() {
        auto win = CCDirector::get()->getWinSize();
        std::uniform_real_distribution<float> x(0.f, win.width);
        std::uniform_real_distribution<float> t(1.f, 3.f);
        for (int i = 0; i < 40; i++) {
            auto miga = CCLabelBMFont::create("PAN", "goldFont.fnt");
            miga->setScale(.5f);
            miga->setPosition({x(rng), win.height + 20.f});
            this->addChild(miga);
            miga->runAction(CCRepeatForever::create(CCRotateBy::create(1.f, 360.f)));
            miga->runAction(CCMoveBy::create(t(rng), {0.f, -win.height - 40.f}));
        }
    }
};

class $modify(PanPlayLayer, PlayLayer) {
    struct Fields {
        Narrador* pan = nullptr;
        std::vector<CCNode*> tumbas;
        int muertes = 0;
        int record = 0;
        int ultimo = -1;
        int racha = 0;
        bool muerto = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        auto pan = Narrador::create();
        this->addChild(pan, 1000);
        m_fields->pan = pan;
        pan->decir(alAzar({"Aqui estoy, manco", "Soy Pan. Te vengo a juzgar", "Suerte, la vas a necesitar"}));
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        auto f = m_fields.self();
        if (!f->pan || f->muerto || !player || !player->m_isDead) return;
        f->muerto = true;
        f->muertes++;
        f->pan->contar(f->muertes);

        int pct = this->getCurrentPercentInt();
        f->racha = pct == f->ultimo ? f->racha + 1 : 0;
        f->ultimo = pct;
        bool nuevo = pct > f->record;
        if (nuevo) f->record = pct;

        std::string frase;
        if (f->racha >= 2) frase = alAzar({"OTRA VEZ AHI?!", "Ya hasta pagas renta ahi", "Ese pico es tu ex, no lo superas"});
        else if (pct >= 90) frase = alAzar({"NOOOOO MAMEEEES", "Yo tambien quiero llorar", "Tan cerca... que pendejada"});
        else if (nuevo && pct >= 20) frase = fmt::format("Record: {}%. Nada mal, we", pct);
        else if (pct < 10) frase = alAzar({"En serio? Ahi?", "Ni el tutorial, carnal", "Mi abuela llega mas lejos"});
        else if (pct < 50) frase = alAzar({"Meh", "Sigue asi y acabas en 2040", "Casi... casi nada"});
        else frase = alAzar({"Ya vas agarrando el pedo", "Uy, eso dolio", "No llores, reintenta"});
        f->pan->decir(frase);

        auto capa = player->getParent();
        if (capa && Mod::get()->getSettingValue<bool>("tumbas")) {
            auto tumba = CCLabelBMFont::create(fmt::format("RIP {}", f->muertes).c_str(), "chatFont.fnt");
            tumba->setPosition(player->getPosition());
            tumba->setOpacity(170);
            capa->addChild(tumba, 100);
            f->tumbas.push_back(tumba);
            if (f->tumbas.size() > 25) {
                f->tumbas.front()->removeFromParent();
                f->tumbas.erase(f->tumbas.begin());
            }
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->muerto = false;
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        auto f = m_fields.self();
        if (!f->pan) return;
        f->pan->decir(fmt::format("LO LOGRASTE CABRON! {} muertes", f->muertes));
        f->pan->fiesta();
    }
};
