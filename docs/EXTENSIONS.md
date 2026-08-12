# Extension API v1

Include `ot/extension.h` and implement `IActionExtension`. Extensions are registered before a match in an `ExtensionRegistry`, then passed to `Terminal` or a future structured session frontend.

```cpp
class Bless final : public ot::IActionExtension {
public:
    ot::ExtensionMetadata metadata() const override {
        return {"example.bless", "Bless", "1.0.0", ot::kExtensionApiVersion, 100, {}};
    }
    std::vector<std::string> verbs() const override { return {"bless"}; }
    ot::ExtensionResult execute(ot::Game& game,
                                const std::string& actor,
                                const ot::ActionCommand&) const override {
        game.p(actor).hp += 1;
        game.log.push_back(actor + " receives Bless +1 HP.");
        return {ot::ExtensionStatus::Applied, "bless applied"};
    }
};
```

## Available hooks

- versioned metadata, dependency declarations, and deterministic `priority + id` order;
- exclusive custom verb ownership with atomic collision validation;
- read-only `beforeAction` rule gates for every built-in and extension action;
- custom command execution inside the normal snapshot transaction;
- optional violation-tolerant declaration and deterministic illegal-effect application;
- read-only, failure-isolated `afterAction` observation;
- identical sandbox simulation through `check(...)`.

Extension `execute` and illegal-effect methods are `const`: per-match mutable data belongs in `Game` or an explicitly modeled extension state, not hidden plugin globals. Unknown exceptions restore the action transaction. Observation-hook exceptions are isolated after resolution so they cannot corrupt an accepted action.

Legality hooks, owned-command execution, and illegal-effect calculation receive the unmarked base `ActionCommand` (`deliberate=false`). This is a security and rules invariant: an extension cannot inspect the `cheat` marker and use that marker itself to make an otherwise legal action illegal. Post-action observers receive the original classified command for audit/UI purposes.

## Compatibility rules

- IDs use lowercase-friendly reverse-domain form such as `org.example.feature` and may contain letters, digits, `.`, `_`, `-`.
- API version mismatch, duplicate IDs, missing/late dependencies, duplicate verbs, and built-in/reserved verb collisions reject registration atomically.
- Register dependencies first. Lower priority runs first; equal priority sorts by canonical extension ID.
- A C++ source API is available now. A stable C ABI and signed dynamic-plugin loader should be added only when binary compatibility and sandbox policy are defined; loading arbitrary shared libraries prematurely would be unsafe.

Planned registries can cover content definitions, scenario directives, localization, bots, UI panels, replay analyzers, server policy, achievements, and platform adapters without weakening the Core dependency boundary.

## External CMake consumption

An installed build exports `OurTown::Core` and `OurTown::Cli` with same-major version compatibility. A standalone first-party module can therefore own its executable and registry:

```cmake
find_package(OurTown 2.5 REQUIRED)
add_executable(my_game main.cpp)
target_link_libraries(my_game PRIVATE OurTown::Cli)
```

See `examples/bless_extension.cpp` for the complete minimal integration. The host retains control of extension construction and registration; Core never discovers or loads arbitrary code implicitly.
