/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 21.11.2025
 */

#ifndef CGP_HPP
#define CGP_HPP

// TODO config.json
#define LAMBDA 4
#define MAX_GENERATIONS 10000

using namespace std;


class CGP {
    private:
        unsigned long genotype[1 + LAMBDA]; // genotype[0] = parent, genotype[1..LAMBDA] = offspring



        unsigned long generateInitialGenotype();

        unsigned long generateOffspring(const unsigned long parentGenotype);

        bool selectFittest();

    public:
        CGP();
        ~CGP() = default;

        void run();

        unsigned long getResult();
};



#endif // CGP_HPP