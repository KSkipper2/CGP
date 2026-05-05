/**
 * VUT FIT
 * Bachelor's Thesis
 * CGP
 *
 * author: Jakub Peňás (xpenasj00)
 * date: 13.03.2025
 */

#include <cstdint>

#include "logicGate.hpp"

using namespace std;


LogicGate::LogicGate(const string& name, uint32_t transCnt, double area) : gateName(name), transistorCnt(transCnt), chipArea(area) {}

AndGate::AndGate(uint32_t bitwidth) : LogicGate("AND", AND_TRANSISTOR_CNT * bitwidth, AND_AREA * bitwidth) {}

uint64_t AndGate::compute(uint64_t input1, uint64_t input2) {
    return input1 & input2;
}

OrGate::OrGate(uint32_t bitwidth) : LogicGate("OR", OR_TRANSISTOR_CNT * bitwidth, OR_AREA * bitwidth) {}

uint64_t OrGate::compute(uint64_t input1, uint64_t input2) {
    return input1 | input2;
}

XorGate::XorGate(uint32_t bitwidth) : LogicGate("XOR", XOR_TRANSISTOR_CNT * bitwidth, XOR_AREA * bitwidth) {}

uint64_t XorGate::compute(uint64_t input1, uint64_t input2) {
    return input1 ^ input2;
}

NandGate::NandGate(uint32_t bitwidth) : LogicGate("NAND", NAND_TRANSISTOR_CNT * bitwidth, NAND_AREA * bitwidth) {}

uint64_t NandGate::compute(uint64_t input1, uint64_t input2) {
    return ~(input1 & input2);
}

NorGate::NorGate(uint32_t bitwidth) : LogicGate("NOR", NOR_TRANSISTOR_CNT * bitwidth, NOR_AREA * bitwidth) {}

uint64_t NorGate::compute(uint64_t input1, uint64_t input2) {
    return ~(input1 | input2);
}

XnorGate::XnorGate(uint32_t bitwidth) : LogicGate("XNOR", XNOR_TRANSISTOR_CNT * bitwidth, XNOR_AREA * bitwidth) {}

uint64_t XnorGate::compute(uint64_t input1, uint64_t input2) {
    return ~(input1 ^ input2);
}

BufGate::BufGate(uint32_t bitwidth) : LogicGate("BUF", BUF_TRANSISTOR_CNT * bitwidth, BUF_AREA * bitwidth) {}

uint64_t BufGate::compute(uint64_t input1, uint64_t) {
    return input1;
}

NotGate::NotGate(uint32_t bitwidth) : LogicGate("NOT", NOT_TRANSISTOR_CNT * bitwidth, NOT_AREA * bitwidth) {}

uint64_t NotGate::compute(uint64_t input1, uint64_t) {
    return ~input1;
}

AddGate::AddGate(uint32_t bitwidth) : LogicGate("ADD", bitwidth == 1 ? XOR_TRANSISTOR_CNT : (bitwidth - 1) * FULL_ADDER_TRANSISTOR_CNT + HALF_ADDER_TRANSISTOR_CNT, bitwidth == 1 ? XOR_AREA : (bitwidth - 1) * FULL_ADDER_AREA + HALF_ADDER_AREA), bitwidth(bitwidth) {
    // precompute mask for bitwidth groups
    // for bitwidth = 2: mask = ... 0011 0011 0011 0011 ...
    // for bitwidth = 4: mask = ... 0000 1111 0000 1111 ...
    mask = 0;
    uint64_t pattern = (1ULL << bitwidth) - 1;
    for (uint32_t i = 0; i < (64 / bitwidth) / 2; i++) {
        mask = (mask << 2 * bitwidth) | pattern;
    }
}

/**
 * @brief Computes addition of two inputs in groups of bits defined by bitwidth, without carry out
 */
uint64_t AddGate::compute(uint64_t input1, uint64_t input2) {
    // optimization
    if (bitwidth == 1) {
        return input1 ^ input2;
    }

    uint64_t oddSum = ((input1 & mask) + (input2 & mask)) & mask;
    uint64_t evenSum= ((input1 & ~mask) + (input2 & ~mask)) & ~mask;

    return oddSum | evenSum;
}