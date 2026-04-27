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
#define BUF_TRANSISTOR_CNT  4
#define NOT_TRANSISTOR_CNT  2

class LogicGate {
    private:
        string gateName;
        uint32_t transistorCnt;
    public:
        LogicGate(const string& name, uint32_t transCnt);
        virtual ~LogicGate() = default;

        virtual uint64_t compute(uint64_t input1, uint64_t input2) = 0;
        string getName() const { return gateName; }
        uint32_t getTransistorCnt() const { return transistorCnt; }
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