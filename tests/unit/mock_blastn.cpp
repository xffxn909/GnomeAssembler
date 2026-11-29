#include <fstream>
#include <string>

int main(int argc, char* argv[]) {
    std::string output_path;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "-out") {
            output_path = argv[i + 1];
            break;
        }
    }
    if (output_path.empty()) return 2;

    std::ofstream output(output_path);
    if (!output) return 3;
    output << "contig_1\tNC_001422.1\t99.5\t20\t20\t5386\t1e-50\t200\t"
              "Enterobacteria phage phiX174, complete genome\n";
    return output ? 0 : 4;
}
