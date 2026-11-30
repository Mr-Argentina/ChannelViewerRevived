#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class $modify(GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);

        if (!Mod::get()->getSettingValue<bool>("channelviewer-enabled"))
        {
            return;
        }

        CCLabelBMFont* text = (CCLabelBMFont*) this->m_uiLayer->getChildByID("channelid");
        if (text) {
            text->setString(("Channel: " + std::to_string(this->m_gameState.m_currentChannel)).c_str());
        }
    }
};

class $modify(UILayer) {
    struct Fields {
        CCLabelBMFont* text = nullptr;
    };

    bool init(GJBaseGameLayer* layer) {
        if (!UILayer::init(layer)) return false;

        auto director = CCDirector::sharedDirector();
        float screenTop = director->getScreenTop();

        m_fields->text = CCLabelBMFont::create("", "bigFont.fnt");

        m_fields->text->setID("channelid");
        m_fields->text->setScale(0.4f);
        m_fields->text->setPosition(5, (int)(screenTop - 2));
        m_fields->text->setAnchorPoint({ 0, 1 });
        m_fields->text->setColor({ 255, 255, 255 });
        m_fields->text->setOpacity(64);
        m_fields->text->setZOrder(999);

        this->addChild(m_fields->text);
        this->updateLayout();

        this->scheduleUpdate();

        return true;
    }
};

class $modify(UpdateCheckerMenuLayer, MenuLayer) {
    struct Fields {
        async::TaskHolder<web::WebResponse> m_listener;
    };

    bool init() {
        if (!MenuLayer::init()) return false;

        static bool checked = false;
        if (checked) return true;
        checked = true;

        auto req = web::WebRequest();
        req.userAgent("ChannelViewerRevived");

        m_fields->m_listener.spawn(
            req.get("https://api.github.com/repos/Mr-Argentina/ChannelViewerRevived/releases/latest"),
            [](web::WebResponse res) {
                if (!res.ok()) return;

                auto jsonRes = res.json();
                if (!jsonRes) return;
                auto json = jsonRes.unwrap();

                auto tagStr = json["tag_name"].asString().unwrapOr("");
                auto htmlUrl = json["html_url"].asString().unwrapOr("https://github.com/Mr-Argentina/ChannelViewerRevived/releases");

                if (auto latestVer = VersionInfo::parse(tagStr)) {
                    if (latestVer.unwrap() > Mod::get()->getVersion()) {
                        geode::createQuickPopup(
                            "ChannelViewer",
                            fmt::format("A new update (<cg>{}</c>) is available on GitHub!", tagStr),
                            "Later", "Update",
                            [htmlUrl](auto, bool btn2) {
                                if (btn2) {
                                    web::openLinkInBrowser(htmlUrl);
                                }
                            }
                        );
                    }
                }
            }
        );

        return true;
    }
};
