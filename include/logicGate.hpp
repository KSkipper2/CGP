/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 13.03.2025
 */

#ifndef LOGIC_GATE_HPP
#define LOGIC_GATE_HPP

#include <cstdint>
#include <string>

using namespace std;


#define AND_TRANSISTOR_CNT  6
#define OR_TRANSISTOR_CNT   6
#define XOR_TRANSISTOR_CNT  12
#define NAND_TRANSISTOR_CNT 4
#define NOR_TRANSISTOR_CNT  4
#define XNOR_TRANSISTOR_CNT 6
#define BUF_TRANSISTOR_CNT  0   // buffer is considered as direct connection
#define NOT_TRANSISTOR_CNT  2

#define FULL_ADDER_TRANSISTOR_CNT 2 * XOR_TRANSISTOR_CNT + 2 * AND_TRANSISTOR_CNT + OR_TRANSISTOR_CNT
#define HALF_ADDER_TRANSISTOR_CNT XOR_TRANSISTOR_CNT + AND_TRANSISTOR_CNT

#define AND_AREA  2.34
#define OR_AREA   2.34
#define XOR_AREA  4.69
#define NAND_AREA 1.87
#define NOR_AREA  2.34
#define XNOR_AREA 4.69
#define BUF_AREA  0.00  // buffer is considered as direct connection
#define NOT_AREA  1.40

#define FULL_ADDER_AREA 2 * XOR_AREA + 2 * AND_AREA + OR_AREA
#define HALF_ADDER_AREA XOR_AREA + AND_AREA


/**
 * @brief Base class for logic gates (representing function genes in CGP)
 */
class LogicGate {
    private:
        string gateName;
        uint32_t transistorCnt;
        double chipArea;        // size in μm^2 and correspond to 45 nm technology; data obtained from Ceska, M.; Matyas, J.; Mrazek, V.; Sekanina, L.; Vasicek, Z. et al. SagTree: Towards efficient mutation in evolutionary circuit approximation. Swarm and Evolutionary Computation, 2022, vol. 69, p. 100986. ISSN 2210-6502. Available at: https://www.sciencedirect.com/science/article/pii/S2210650221001486.
    public:
        LogicGate(const string& name, uint32_t transCnt, double area);
        virtual ~LogicGate() = default;

        virtual uint64_t compute(uint64_t input1, uint64_t input2) = 0;
        string getName() const { return gateName; }
        uint32_t getTransistorCnt() const { return transistorCnt; }
        double getChipArea() const { return chipArea; }
};


class AndGate : public LogicGate {
    public:
        AndGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

class OrGate : public LogicGate {
    public:
        OrGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

class XorGate : public LogicGate {
    public:
        XorGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

class NandGate : public LogicGate {
    public:
        NandGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

class NorGate : public LogicGate {
    public:
        NorGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

class XnorGate : public LogicGate {
    public:
        XnorGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

class BufGate : public LogicGate {
    public:
        BufGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t) override;
};

class NotGate : public LogicGate {
    public:
        NotGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t) override;
};

class AddGate : public LogicGate {
    private:
        uint32_t bitwidth;
        uint64_t mask;
    public:
        AddGate(uint32_t bitwidth);
        uint64_t compute(uint64_t input1, uint64_t input2) override;
};

#endif // LOGIC_GATE_HPP