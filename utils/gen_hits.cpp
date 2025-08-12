#include <CLI/CLI.hpp>
#include <iostream>
#include <cstdint>

#include "itksw/pix/endec/HitMapGenerator.hpp"
#include "itksw/pix/endec/json_serdes.hpp"

using namespace itksw::pix::endec;

int main(int argc, char** argv) {
    CLI::App app{"Hit generation command line tool"};

    // General options
    bool check = false;
    int N_events = -1; // -1 is an intended value, meaning infinite
    uint32_t seed = 0;
    bool seed_provided = false;
    app.add_option("N_events", N_events, "Number of events")
        ->check(CLI::PositiveNumber);
    app.add_option("--seed", seed, "Random seed")
        ->default_val(12345)
        ->capture_default_str()->transform([&seed_provided](const std::string &input) {
            seed_provided = true;
        return input;
    });
    app.add_flag("--check", check, "Check against generator, rather than generating");
    app.require_subcommand(1);

    // Fixed occ Options

    auto *fixed_occ = app.add_subcommand("fixed_occ", "Generate fixed number of hits per event");

    int N_hits = 0;
    fixed_occ->add_option("N_hits", N_hits, "Number of hits per event")
        ->required()
        ->check(CLI::PositiveNumber);

    // Fixed prob options    

    auto *fixed_prob = app.add_subcommand("fixed_prob", "Hits are set with fixed probability");

    float occ = 0;
    fixed_prob->add_option("Occupancy", occ, "Chip occupancy (0.0 - 1.0)")
        ->required()
        ->check(CLI::Range(0.0, 1.0));

    CLI11_PARSE(app, argc, argv);

    // Make generator

    std::unique_ptr<HitGen> gen;
    if (fixed_occ->parsed()) {
        gen = std::make_unique<FixedOccHitGen>(seed, N_hits);
    }
    else if (fixed_prob->parsed()) {
        gen = std::make_unique<FixedProbGenerator>(seed, occ);
    }
    else {
        assert(false); // Unimplemented
    }

    // Check
    if (check) {
        JSONReader reader(std::cin);
        JSONFileType type;
        if (!reader.read_filetype(type)) {
            std::cerr << "Cannot read filetype " << type << std::endl;
            return -1;
        }
        if (type != FILETYPE_HITMAPS) {
            std::cerr << "Can only check against hitmaps, but got type " << type << std::endl;
            return -1;
        }

        HitVec read_vec;
        HitVec gen_vec;
        int iteration = 0;
        while (reader.read_hitvec(read_vec)) {
            apply_generator(*gen, gen_vec);
            if (gen_vec != read_vec) {
                std::cerr << "Mismatch in iteration " << iteration << std::endl;
                return 2;
            }
            iteration += 1;
        }
        if (reader.has_errors()) {
            reader.print_errors(std::cerr, "reading hitmaps");
            return -1;
        }
    }
    // Generate
    else {
        JSONWriter writer(std::cout);
        writer.write_filetype(FILETYPE_HITMAPS);
        // N_events can be -1 -> loop forever
        for (int evt = 0; evt < N_events || N_events == -1 ; evt++) {
            HitVec vec;
            apply_generator(*gen, vec);
            vec.reorder_by_qcore();
            writer.write_hitvec(vec);
        }
    }

    return 0;
}
