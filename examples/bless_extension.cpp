#include "ot/terminal.h"

class Bless final : public ot::IActionExtension {
public:
    ot::ExtensionMetadata metadata() const override {
        return {"org.example.bless", "Bless", "1.0.0",
                ot::kExtensionApiVersion, 100, {}};
    }

    std::vector<std::string> verbs() const override { return {"bless"}; }

    ot::ExtensionResult execute(ot::Game& game, const std::string& actor,
                                const ot::ActionCommand&) const override {
        game.p(actor).hp += 1;
        game.log.push_back(actor + " receives Bless +1 HP.");
        return {ot::ExtensionStatus::Applied, "bless applied"};
    }
};

int main() {
    auto extensions = std::make_shared<ot::ExtensionRegistry>();
    extensions->registerExtension(std::make_shared<Bless>());
    ot::Game game({{"A", "red"}, {"B", "blue"}, {"C", "blue"}}, 4);
    ot::Terminal(std::move(game), std::nullopt, std::move(extensions)).run();
}
