// @FILE [tag: preprocessor, method] [summary: Method group 'pp' for the expression engine] [description: Text helper methods used inside preprocessor macros, group added to the runtime under namespace 'pp', invoked as pp::center(...) and friends.] [name: gd_preprocessor_method_01.h] [type: header]

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "../expression/gd_expression.h"
#include "../expression/gd_expression_value.h"
#include "../expression/gd_expression_runtime.h"

#ifndef _GD_EXPRESSION_BEGIN
#define _GD_EXPRESSION_BEGIN namespace gd { namespace expression {
#define _GD_EXPRESSION_END   } }
#endif

_GD_EXPRESSION_BEGIN

/**
 * @brief Center text within a field of given width.
 * @param vectorArgument Vector of arguments: [0]=input string, [1]=width (as integer).
 * @param pvalueResult Pointer to store the result string.
 * @return Pair of success flag and error message.
 */
std::pair<bool, std::string> pp_center_g(const std::vector<value>& vectorArgument, value* pvalueResult);

/**
 * @brief Right-align text within a field of given width.
 * @param vectorArgument Vector of arguments: [0]=input string, [1]=width (as integer).
 * @param pvalueResult Pointer to store the result string.
 * @return Pair of success flag and error message.
 */
std::pair<bool, std::string> pp_pad_g(const std::vector<value>& vectorArgument, value* pvalueResult);

/**
 * @brief Word-wrap text at the given width, lines are joined with newline.
 * @param vectorArgument Vector of arguments: [0]=input string, [1]=width (as integer).
 * @param pvalueResult Pointer to store the result string.
 * @return Pair of success flag and error message.
 */
std::pair<bool, std::string> pp_wrap_g(const std::vector<value>& vectorArgument, value* pvalueResult);

/**
 * @brief Table of preprocessor text methods, group namespace 'pp', invoked as pp::name(...).
 *        MUST be in alphabetical order - runtime::validate() checks this.
 */
const method pmethodPreprocessor_g[] = {
   { (void*)&pp_center_g, "center", 2, 1 }, ///< pp::center(text, width) - center text in a field of width
   { (void*)&pp_pad_g,    "pad",    2, 1 }, ///< pp::pad(text, width) - right-align text in a field of width
   { (void*)&pp_wrap_g,   "wrap",   2, 1 }, ///< pp::wrap(text, width) - word-wrap text at width
};

constexpr size_t uMethodPreprocessorSize_g = sizeof(pmethodPreprocessor_g) / sizeof(method);

_GD_EXPRESSION_END
