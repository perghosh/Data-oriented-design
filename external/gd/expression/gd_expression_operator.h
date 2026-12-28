// @FILE [tag: expression, operator] [description: Declarations for expression operator functionality] [name: gd_expression_operator.h] [type: header]
/**
* @file gd_expression_operator.h
* @brief Operator overloads for VALUE objects
*
* This file contains operator overloads for the VALUE class, allowing for
* intuitive arithmetic operations between VALUE objects.
*/

#pragma once

#include <cassert>
#include <fstream>
#include <functional>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <variant>

#include "gd_expression.h"

#ifndef _GD_EXPRESSION_BEGIN
#define _GD_EXPRESSION_BEGIN namespace gd { namespace expression {
#define _GD_EXPRESSION_END } }
#endif

_GD_EXPRESSION_BEGIN


/** ---------------------------------------------------------------------------
 * @brief Adds two VALUE objects together
 *
 * This function handles addition of integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of addition, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE add(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() + r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() + r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() + r_.get_string());
   }

   if(pruntime != nullptr) pruntime->add("[add] - Invalid addition operation", tag_error{});

   return VALUE();
}

/** --------------------------------------------------------------------------- add_assign
 * @brief Adds a value to a runtime variable and stores the result.
 *
 * The left operand contains the variable name, while the runtime provides the variable's current value.
 * Addition follows the same type-synchronization rules as `add()`. The variable is updated only when
 * addition succeeds and is left unchanged when validation, lookup, or addition fails.
 *
 * @code
 * runtime runtime_;
 * runtime_.add("score", int64_t{ 10 });
 * value valueVariableName{ std::string{ "score" } };
 * value valueIncrement{ int64_t{ 5 } };
 * value valueResult = add_assign(valueVariableName, valueIncrement, &runtime_);
 * assert(valueResult.get_integer() == 15);
 * assert(std::get<int64_t>(runtime_.get_variable("score")) == 15);
 * @endcode
 *
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand to add to the current variable value.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when validation, lookup, or addition fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE add_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{                                                                              assert(pruntime != nullptr);
   if(pruntime == nullptr) return VALUE();

   // ## left operand carries the variable name, the result is assigned back to that variable
   if(l_.is_string() == false) { pruntime->add("[add_assign] - Not a variable", tag_error{}); return VALUE(); }

   const std::string_view stringVariableName = l_.get_string();

   const int iIndex = pruntime->find_variable(stringVariableName);
   if(iIndex < 0) { pruntime->add("[add_assign] - Variable not found: " + std::string(stringVariableName), tag_error{}); return VALUE(); }

   VALUE valueCurrent(pruntime->get_variable(static_cast<size_t>(iIndex))); // current value of the variable
   VALUE valueResult = add(valueCurrent, r_, pruntime);                          // same addition rules as "+"

   if(valueResult.is_null() == false)                                            // only store a valid result, never overwrite the variable with null
   {
      pruntime->set_variable(static_cast<size_t>(iIndex), valueResult);
   }

   return valueResult;
}


/** ---------------------------------------------------------------------------
 * @brief Subtracts one VALUE object from another
 *
 * This function handles subtraction of integers and floating point numbers.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand (minuend)
 * @param r_ Right operand (subtrahend)
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of subtraction, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE subtract(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() - r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() - r_.get_double());
   }
   if(pruntime != nullptr) pruntime->add("[subtract] - Invalid subtract operation", tag_error{});
   return VALUE();
}

/**
 * @brief Subtracts a value from a runtime variable and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand to subtract from the current variable value.
 * @param pruntime Pointer to the runtime environment.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE subtract_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   assert(pruntime != nullptr);
   if(pruntime == nullptr) return VALUE();

   if(l_.is_string() == false) { pruntime->add("[subtract_assign] - Not a variable", tag_error{}); return VALUE(); }

   const std::string_view stringVariableName = l_.get_string();
   const int iIndex = pruntime->find_variable(stringVariableName);
   if(iIndex < 0) { pruntime->add("[subtract_assign] - Variable not found: " + std::string(stringVariableName), tag_error{});  return VALUE(); }

   VALUE valueCurrent(pruntime->get_variable(static_cast<size_t>(iIndex)));
   VALUE valueResult = subtract(valueCurrent, r_, pruntime);
   if(valueResult.is_null() == false)
   {
      pruntime->set_variable(static_cast<size_t>(iIndex), valueResult);
   }

   return valueResult;
}

/** ---------------------------------------------------------------------------
 * @brief Multiplies two VALUE objects
 *
 * This function handles multiplication of integers and floating point numbers.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand (multiplicand)
 * @param r_ Right operand (multiplier)
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of multiplication, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE multiply(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() * r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() * r_.get_double());
   }
   if(pruntime != nullptr) pruntime->add("[multiply] - Invalid multiply operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Divides one VALUE object by another
 *
 * This function handles division of integers and floating point numbers.
 * Values are synchronized to ensure type compatibility before operation. Invalid integer division returns null.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand (dividend)
 * @param r_ Right operand (divisor)
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of division, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE divide(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true)
      {
         const int64_t iLeft = l_.get_integer();
         const int64_t iRight = r_.get_integer();
         if(iRight != 0 && (iLeft != std::numeric_limits<int64_t>::min() || iRight != -1))
         {
            return VALUE(iLeft / iRight);
         }
      }
      if(l_.is_double() == true) return VALUE(l_.get_double() / r_.get_double());
   }
   if(pruntime != nullptr) pruntime->add("[divide] - Invalid divide operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Calculates modulo (remainder) of division between two VALUE objects
 *
 * This function handles modulo operation for integers only.
 * Values are synchronized to ensure type compatibility before operation. Invalid integer modulo returns null.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand (dividend)
 * @param r_ Right operand (divisor)
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of modulo operation, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE modulo(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true && l_.is_integer() == true)
   {
      const int64_t iLeft = l_.get_integer();
      const int64_t iRight = r_.get_integer();
      if(iRight != 0 && (iLeft != std::numeric_limits<int64_t>::min() || iRight != -1))
      {
         return VALUE(iLeft % iRight);
      }
   }
   if(pruntime != nullptr) pruntime->add("[modulo] - Invalid modulo operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Checks if one VALUE object is greater than another
 *
 * This function compares integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Boolean result of comparison, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE greater(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() > r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() > r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() > r_.get_string());
   }
   if(pruntime != nullptr) pruntime->add("[greater] - Invalid greater operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Checks if one VALUE object is less than another
 *
 * This function compares integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Boolean result of comparison, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE less(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() < r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() < r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() < r_.get_string());
   }
   if(pruntime != nullptr) pruntime->add("[less] - Invalid less operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Checks if one VALUE object is greater than or equal to another
 *
 * This function compares integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Boolean result of comparison, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE greater_equal(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() >= r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() >= r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() >= r_.get_string());
   }
   if(pruntime != nullptr) pruntime->add("[greater_equal] - Invalid greater_equal operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Checks if one VALUE object is less than or equal to another
 *
 * This function compares integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Boolean result of comparison, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE less_equal(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() <= r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() <= r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() <= r_.get_string());
   }
   if(pruntime != nullptr) pruntime->add("[less_equal] - Invalid less_equal operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Checks if two VALUE objects are equal
 *
 * This function compares integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Boolean result of comparison, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE equal(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() == r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() == r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() == r_.get_string());
   }
   else
   {
      if(l_.is_null() == true && r_.is_null() == true) return VALUE(false); // null are always false on equality
   }
   if(pruntime != nullptr) pruntime->add("[equal] - Invalid equal operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Checks if two VALUE objects are not equal
 *
 * This function compares integers, floating point numbers, and strings.
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Boolean result of comparison, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE not_equal(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() != r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() != r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string() != r_.get_string());
   }
   if(pruntime != nullptr) pruntime->add("[equal] - Invalid equal operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Performs bitwise AND operation on two VALUE objects
 *
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of bitwise AND, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE bitwise_and(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() & r_.get_integer());
   }
   if(pruntime != nullptr) pruntime->add("[and] - Invalid and operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Performs logical AND operation on two VALUE objects
 *
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of logical AND, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE logical_and(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_bool() == true) return VALUE(l_.get_bool() && r_.get_bool());
      if(l_.is_integer() == true) return VALUE(l_.get_integer() && r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() && r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string().empty() == false && r_.get_string().empty() == false);
   }
   if(pruntime != nullptr) pruntime->add("[and] - Invalid and operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Performs bitwise OR operation on two VALUE objects
 *
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of bitwise OR, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE bitwise_or(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() | r_.get_integer());
   }
   if(pruntime != nullptr) pruntime->add("[and] - Invalid and operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Performs logical OR operation on two VALUE objects
 *
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of logical OR, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE logical_or(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_bool() == true) return VALUE(l_.get_bool() || r_.get_bool());
      if(l_.is_integer() == true) return VALUE(l_.get_integer() || r_.get_integer());
      if(l_.is_double() == true) return VALUE(l_.get_double() || r_.get_double());
      if(l_.is_string() == true) return VALUE(l_.get_string().empty() == false || r_.get_string().empty() == false);
   }
   if(pruntime != nullptr) pruntime->add("[and] - Invalid and operation", tag_error{});
   return VALUE();
}

/** ---------------------------------------------------------------------------
 * @brief Performs bitwise XOR operation on two VALUE objects
 *
 * Values are synchronized to ensure type compatibility before operation.
 *
 * @tparam VALUE The value type being operated on
 * @tparam RUNTIME Runtime environment type for error reporting
 * @param l_ Left operand
 * @param r_ Right operand
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr)
 * @return VALUE Result of bitwise XOR, or empty VALUE on error
 */
template<typename VALUE, typename RUNTIME>
VALUE bitwise_xor(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true)
   {
      if(l_.is_integer() == true) return VALUE(l_.get_integer() ^ r_.get_integer());
   }
   if(pruntime != nullptr) pruntime->add("[and] - Invalid and operation", tag_error{});
   return VALUE();
}

/**
 * @brief Shifts an integer VALUE to the left.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type for error reporting.
 * @param l_ Value to shift.
 * @param r_ Shift count, which must be between zero and 63.
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr).
 * @return Shifted integer, or null when the operands are invalid.
 */
template<typename VALUE, typename RUNTIME>
VALUE left_shift(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true && l_.is_integer() == true)
   {
      const int64_t iShift = r_.get_integer();
      if(iShift >= 0 && iShift < 64) return VALUE(static_cast<int64_t>(static_cast<uint64_t>(l_.get_integer()) << iShift));
   }
   if(pruntime != nullptr) pruntime->add("[left_shift] - Invalid shift operation", tag_error{});
   return VALUE();
}

/**
 * @brief Shifts an integer VALUE to the right.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type for error reporting.
 * @param l_ Value to shift.
 * @param r_ Shift count, which must be between zero and 63.
 * @param pruntime Pointer to runtime environment for error reporting (can be nullptr).
 * @return Shifted integer, or null when the operands are invalid.
 */
template<typename VALUE, typename RUNTIME>
VALUE right_shift(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   bool bOk = l_.synchronize(r_, pruntime);
   if(bOk == true && l_.is_integer() == true)
   {
      const int64_t iShift = r_.get_integer();
      if(iShift >= 0 && iShift < 64) return VALUE(l_.get_integer() >> iShift);
   }
   if(pruntime != nullptr) pruntime->add("[right_shift] - Invalid shift operation", tag_error{});
   return VALUE();
}

/**
 * @brief Applies an operation to a runtime variable and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @tparam OPERATION Callable operation type accepting two values and a runtime pointer.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand for the operation.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @param stringOperation Operation name used in runtime error messages.
 * @param operation_ Operation to apply to the current variable value.
 * @return The updated value, or null when validation, lookup, or the operation fails.
 */
template<typename VALUE, typename RUNTIME, typename OPERATION>
VALUE compound_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime, const std::string_view& stringOperation, OPERATION operation_)
{
   assert(pruntime != nullptr);
   if(pruntime == nullptr) return VALUE();

   if(l_.is_string() == false)
   {
      pruntime->add("[" + std::string(stringOperation) + "] - Not a variable", tag_error{});
      return VALUE();
   }

   const std::string_view stringVariableName = l_.get_string();
   const int iIndex = pruntime->find_variable(stringVariableName);
   if(iIndex < 0)
   {
      pruntime->add("[" + std::string(stringOperation) + "] - Variable not found: " +
                    std::string(stringVariableName), tag_error{});
      return VALUE();
   }

   VALUE valueCurrent(pruntime->get_variable(static_cast<size_t>(iIndex)));
   VALUE valueResult = operation_(valueCurrent, r_, pruntime);
   if(valueResult.is_null() == false)
   {
      pruntime->set_variable(static_cast<size_t>(iIndex), valueResult);
   }

   return valueResult;
}

/**
 * @brief Multiplies a runtime variable by a value and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand to multiply with the current variable value.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE multiply_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "multiply_assign", multiply<VALUE, RUNTIME>);
}

/**
 * @brief Divides a runtime variable by a value and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Divisor for the current variable value.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE divide_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "divide_assign", divide<VALUE, RUNTIME>);
}

/**
 * @brief Applies modulo to a runtime variable and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Divisor for the current variable value.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE modulo_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "modulo_assign", modulo<VALUE, RUNTIME>);
}

/**
 * @brief Applies bitwise AND to a runtime variable and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand for the bitwise operation.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE bitwise_and_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "bitwise_and_assign", bitwise_and<VALUE, RUNTIME>);
}

/**
 * @brief Applies bitwise OR to a runtime variable and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand for the bitwise operation.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE bitwise_or_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "bitwise_or_assign", bitwise_or<VALUE, RUNTIME>);
}

/**
 * @brief Applies bitwise XOR to a runtime variable and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Right operand for the bitwise operation.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE bitwise_xor_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "bitwise_xor_assign", bitwise_xor<VALUE, RUNTIME>);
}

/**
 * @brief Shifts a runtime variable left and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Shift count for the current variable value.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE left_shift_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "left_shift_assign", left_shift<VALUE, RUNTIME>);
}

/**
 * @brief Shifts a runtime variable right and stores a successful result.
 * @tparam VALUE The value type being operated on.
 * @tparam RUNTIME Runtime environment type providing variable access and error reporting.
 * @param l_ Value carrying the runtime variable name.
 * @param r_ Shift count for the current variable value.
 * @param pruntime Pointer to the runtime environment; must not be null.
 * @return The updated value, or null when the operation fails.
 */
template<typename VALUE, typename RUNTIME>
VALUE right_shift_assign(VALUE& l_, VALUE& r_, RUNTIME* pruntime)
{
   return compound_assign(l_, r_, pruntime, "right_shift_assign", right_shift<VALUE, RUNTIME>);
}


_GD_EXPRESSION_END
