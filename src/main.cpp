#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/loader/Event.hpp>
#include <matjson.hpp>

using namespace geode::prelude;

namespace {
    constexpr const char* WORKER_URL = "https://aisenderoblox.grejaldojasperchris.workers.dev";
    constexpr const char* AI_MODEL = "openai/gpt-oss-120b";
}

class $modify(AiMenuLayer, MenuLayer) {
    struct Fields {
        EventListener<web::WebTask> m_listener;
    };

    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto spr = CCSprite::createWithSpriteFrameName("GJ_chatBtn_001.png");
        if (!spr) {
            spr = CCSprite::create("GJ_button_01.png");
        }

        auto btn = CCMenuItemSpriteExtra::create(
            spr,
            this,
            menu_selector(AiMenuLayer::onAiButton)
        );
        btn->setID("ai-chat-btn"_spr);

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }

        return true;
    }

    void onAiButton(CCObject*) {
        matjson::Value userMsg = matjson::Value::object();
        userMsg.set("role", "user");
        userMsg.set("content", "hi");

        matjson::Array messages;
        messages.push_back(userMsg);

        matjson::Value payload = matjson::Value::object();
        payload.set("model", AI_MODEL);
        payload.set("messages", messages);

        m_fields->m_listener.bind([](web::WebTask::Event* e) {
            if (auto res = e->getValue()) {
                if (!res->ok()) {
                    FLAlertLayer::create(
                        "AI Error",
                        fmt::format("Request failed with HTTP {}", res->code()),
                        "OK"
                    )->show();
                    return;
                }

                std::string reply = res->string().unwrapOr("Empty response");
                if (auto parsed = res->json().ok()) {
                    auto obj = parsed.value();
                    if (obj.contains("reply") && obj["reply"].isString()) {
                        reply = obj["reply"].asString().unwrapOr(reply);
                    }
                }

                FLAlertLayer::create("AI Reply", reply, "OK")->show();
            } else if (e->isCancelled()) {
                FLAlertLayer::create("AI Chat", "Request cancelled.", "OK")->show();
            }
        });

        auto req = web::WebRequest();
        req.header("Content-Type", "application/json");
        req.bodyJSON(payload);
        m_fields->m_listener.setFilter(req.post(WORKER_URL));
    }
};
