#include <CLI/CLI.hpp>
#include <iostream>
#include <cstdint>

#include "itkpix-endec/HitMapGenerator.hpp"
#include "itkpix-endec/json_serdes.hpp"

using namespace itksw::itkpix::endec;

int main(int argc, char** argv) {
    CLI::App app{"gen_hits command line tool"};

    // Subcommand 'fixed'
    int N_hits = 0;
    int N_events = -1; // -1 is an intended value, meaning infinite
    uint32_t seed = 0;
    bool seed_provided = false;

    auto *fixed = app.add_subcommand("fixed", "Generate fixed number of hits per event");
    fixed->required();

    fixed->add_option("N_hits", N_hits, "Number of hits per event")
        ->required()
        ->check(CLI::PositiveNumber);
    fixed->add_option("N_events", N_events, "Number of events")
        ->check(CLI::PositiveNumber);
    fixed->add_option("--seed", seed, "Random seed")
        ->default_val(12345)
        ->capture_default_str()->transform([&seed_provided](const std::string &input) {
        seed_provided = true;
        return input;
    });

    CLI11_PARSE(app, argc, argv);

    JSONWriter writer(std::cout);
    writer.write_filetype(FILETYPE_HITMAPS);

    if (fixed->parsed()) {
        FixedOccHitGen gen(seed, N_hits);

        // N_events can be -1 -> loop forever
        for (int evt = 0; evt < N_events || N_events == -1 ; evt++) {
            HitVec vec;
            apply_generator(gen, vec);
            vec.reorder_by_qcore();
            writer.write_hitvec(vec);
        }
    }

    return 0;
}
