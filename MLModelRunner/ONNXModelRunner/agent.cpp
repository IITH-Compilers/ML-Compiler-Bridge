//===- agent.cpp - RL Agent/Model for ONNX Runner --------------*- C++ -*-===//
//
// Part of the MLCompilerBridge Project, under the Apache License v2.0 with LLVM
// Exceptions. See the LICENSE file for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file
/// This file defines the Agent class, which is a wrapper around the ONNXModel
/// class.
///
//===----------------------------------------------------------------------===//

#include "MLModelRunner/ONNXModelRunner/agent.h"
#include "MLModelRunner/Utils/Debug.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <numeric>
#include <iostream>

namespace MLBridge {

Agent::Agent(std::string modelPath) {
  // Create model object here
  this->model = new ONNXModel(modelPath.c_str());
}

unsigned Agent::computeAction(Observation &input) {
  // Call model on input
  assert(input.size() > 0);
  llvm::SmallVector<float, 100> model_input(input.begin(), input.end());
  llvm::SmallVector<float, 100> model_output;

  this->model->run(model_input, model_output);

  // select action from model output
  auto max = std::max_element(model_output.begin(),
                              model_output.end()); // [2, 4)
  int argmaxVal = std::distance(model_output.begin(), max);

  MLBRIDGE_DEBUG(
      std::cout << "---------------MODEL OUTPUT VECTOR:----------------\n";
      for (auto e
           : model_output) { std::cout << e << " "; } std::cout
      << "\nmax value and index are " << *max << " " << argmaxVal << "\n";);
  return argmaxVal;
}

std::vector<int64_t>
Agent::computeMultiAction(Observation &input,
                          const std::vector<size_t> &headSizes) {
  assert(input.size() > 0);
  llvm::SmallVector<float, 100> model_input(input.begin(), input.end());
  llvm::SmallVector<float, 100> model_output;

  this->model->run(model_input, model_output);

  std::vector<int64_t> actions;
  if (!headSizes.empty()) {
    size_t totalExpected = 0;
    for (size_t sz : headSizes)
      totalExpected += sz;
    if (model_output.size() >= totalExpected) {
      size_t offset = 0;
      for (size_t sz : headSizes) {
        // if (sz == 600) {
        //   std::cerr << "ONNX node_logits: ";
        //   for (size_t i = 0; i < sz; i++)
        //     std::cerr << model_output[offset + i] << (i + 1 < sz ? " " : "\n");
        // }
        auto beginIt = model_output.begin() + offset;
        auto endIt = beginIt + sz;
        auto maxIt = std::max_element(beginIt, endIt);
        actions.push_back(std::distance(beginIt, maxIt));
        offset += sz;
      }
      return actions;
    }
  }

  // If the ONNX model directly outputs [node, color] (2 scalar values):
  if (model_output.size() == 2) {
    actions.push_back(static_cast<int64_t>(std::llround(model_output[0])));
    actions.push_back(static_cast<int64_t>(std::llround(model_output[1])));
    return actions;
  }

  auto max = std::max_element(model_output.begin(), model_output.end());
  actions.push_back(std::distance(model_output.begin(), max));
  return actions;
}

} // namespace MLBridge
