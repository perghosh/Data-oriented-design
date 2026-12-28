// @FILE [tag: expression, token, calculate] [description: Implementation of expression token calculate functionality] [name: gd_expression_token_calculate.cpp] [type: source]

// ### Jump table
// Search for `[jump: name]` markers below to navigate to important sections.
//
// - calculate__     Public default and optimized postfix-expression entry points.

// ============================================================================
// Two modes, chosen by the caller:
//
//   OPTIMIZE = false  (default)  never writes to the tokens. The compiled tokens stay
//                                strictly read-only, so one `code` object can be shared by
//                                several threads without any synchronisation.
//   OPTIMIZE = true              caches variable index and operator code in the token
//                                (m_uIndex + eTokenFlagIndexed) and uses an inline fast path
//                                for int64/double operands. Contract: the runtime variable
//                                layout is the same as when the cache was filled (variables
//                                only appended), and the tokens are not shared between threads.
// ============================================================================

#include <array>
#include <memory_resource>
#include <stack>

#include "../gd_stack_transport.h"

#include "gd_expression_operator.h"
#include "gd_expression_runtime.h"
#include "gd_expression_token.h"
#include "gd_expression_method_01.h"

_GD_EXPRESSION_BEGIN


/** --------------------------------------------------------------------------- is_compound_operator_g
 * @brief Identifies compound assignment operator codes.
 * @param uOperator Operator code to inspect.
 * @return true if the code represents compound assignment.
 */
inline bool is_compound_operator_g(uint32_t uOperator)
{
   switch(uOperator)
   {
   case token::eOperatorAddAssign:
   case token::eOperatorSubtractAssign:
   case token::eOperatorMultiplyAssign:
   case token::eOperatorDivideAssign:
   case token::eOperatorModulusAssign:
   case token::eOperatorBitwiseAndAssign:
   case token::eOperatorBitwiseOrAssign:
   case token::eOperatorBitwiseXorAssign:
   case token::eOperatorLeftShiftAssign:
   case token::eOperatorRightShiftAssign:
      return true;
   default:
      return false;
   }
}

/** --------------------------------------------------------------------------- evaluate_compound_g
 * @brief Evaluates a compound assignment and stores its successful result.
 * @param uOperator Compound assignment operator code.
 * @param valueVariableName Value carrying the runtime variable name.
 * @param valueRight Right operand for the compound operation.
 * @param pruntime Runtime containing the target variable.
 * @return The updated variable value, or null if evaluation fails.
 */
value evaluate_compound_g(uint32_t uOperator, value& valueVariableName, value& valueRight, runtime* pruntime)
{
   switch(uOperator)
   {
   case token::eOperatorAddAssign: return add_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorSubtractAssign: return subtract_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorMultiplyAssign: return multiply_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorDivideAssign: return divide_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorModulusAssign: return modulo_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorBitwiseAndAssign: return bitwise_and_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorBitwiseOrAssign: return bitwise_or_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorBitwiseXorAssign: return bitwise_xor_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorLeftShiftAssign: return left_shift_assign(valueVariableName, valueRight, pruntime);
   case token::eOperatorRightShiftAssign: return right_shift_assign(valueVariableName, valueRight, pruntime);
   default: break;
   }

   std::string stringOperator(token::operator_s(uOperator));
   if(pruntime != nullptr) { pruntime->add("[evaluate_compound_g] - Unsupported assignment operator: " + stringOperator, tag_error{}); }
   throw std::invalid_argument("Unsupported assignment operator: " + stringOperator);
}


// ----------------------------------------------------------------------------
// ## Operator evaluation
// ----------------------------------------------------------------------------

/** --------------------------------------------------------------------------- evaluate_fast_g
 * @brief Evaluates a fast arithmetic or comparison operation on two compatible values and stores the result in the left value.
 * @param uOperator The operator to apply, specified by a token operator value.
 * @param valueLeft The left operand. Its numeric value is updated with the operation result when successful.
 * @param valueRight The right operand to use in the operation.
 * @return True if both operands have the same supported numeric type and the operation succeeds; otherwise, false.
 */
inline bool evaluate_fast_g( uint32_t uOperator, value& valueLeft, const value& valueRight )
{
   if( auto* piLeft = std::get_if<int64_t>( &valueLeft.m_value ) )
   {
      const auto* piRight = std::get_if<int64_t>( &valueRight.m_value );
      if( piRight == nullptr ) return false;

      const int64_t iLeft = *piLeft;
      const int64_t iRight = *piRight;

      switch( uOperator )
      {
      case token::eOperatorAdd:               *piLeft = iLeft + iRight; return true;
      case token::eOperatorSubtract:          *piLeft = iLeft - iRight; return true;
      case token::eOperatorMultiply:          *piLeft = iLeft * iRight; return true;
      case token::eOperatorDivide:
         if( iRight == 0 || ( iRight == -1 && iLeft == std::numeric_limits<int64_t>::min() ) ) return false;
         *piLeft = iLeft / iRight; return true;
      case token::eOperatorModulus:
         if( iRight == 0 || ( iRight == -1 && iLeft == std::numeric_limits<int64_t>::min() ) ) return false;
         *piLeft = iLeft % iRight; return true;
      case token::eOperatorEqual:             valueLeft = ( iLeft == iRight ); return true;   // writes a bool, same as the generic operators
      case token::eOperatorNotEqual:          valueLeft = ( iLeft != iRight ); return true;
      case token::eOperatorLessThan:          valueLeft = ( iLeft <  iRight ); return true;
      case token::eOperatorLessThanEqual:     valueLeft = ( iLeft <= iRight ); return true;
      case token::eOperatorGreaterThan:       valueLeft = ( iLeft >  iRight ); return true;
      case token::eOperatorGreaterThanEqual:  valueLeft = ( iLeft >= iRight ); return true;
      default: assert(false); return false;
      }
   }

   if( auto* pdLeft = std::get_if<double>( &valueLeft.m_value ) )
   {
      const auto* pdRight = std::get_if<double>( &valueRight.m_value );
      if( pdRight == nullptr ) return false;

      const double dLeft = *pdLeft;
      const double dRight = *pdRight;

      switch( uOperator )
      {
      case token::eOperatorAdd:               *pdLeft = dLeft + dRight; return true;
      case token::eOperatorSubtract:          *pdLeft = dLeft - dRight; return true;
      case token::eOperatorMultiply:          *pdLeft = dLeft * dRight; return true;
      case token::eOperatorDivide:            *pdLeft = dLeft / dRight; return true;
      case token::eOperatorEqual:             valueLeft = ( dLeft == dRight ); return true;
      case token::eOperatorNotEqual:          valueLeft = ( dLeft != dRight ); return true;
      case token::eOperatorLessThan:          valueLeft = ( dLeft <  dRight ); return true;
      case token::eOperatorLessThanEqual:     valueLeft = ( dLeft <= dRight ); return true;
      case token::eOperatorGreaterThan:       valueLeft = ( dLeft >  dRight ); return true;
      case token::eOperatorGreaterThanEqual:  valueLeft = ( dLeft >= dRight ); return true;
      default: assert(false);  return false;
      }
   }

   return false;
}

/// @brief evaluate operator using the operator code (token::enumOperator), the enum values are dense so this is a jump table.
/// Operators without an implementation end up as an explicit error instead of being matched by their first character.
value evaluate_operator_g( uint32_t uOperator, value& valueLeft, value& valueRight, runtime* pruntime )
{
   switch( uOperator )
   {
   case token::eOperatorAdd:               return add( valueLeft, valueRight, pruntime );
   case token::eOperatorSubtract:          return subtract( valueLeft, valueRight, pruntime );
   case token::eOperatorMultiply:          return multiply( valueLeft, valueRight, pruntime );
   case token::eOperatorDivide:            return divide( valueLeft, valueRight, pruntime );
   case token::eOperatorModulus:           return modulo( valueLeft, valueRight, pruntime );
   case token::eOperatorEqual:             return equal( valueLeft, valueRight, pruntime );
   case token::eOperatorNotEqual:          return not_equal( valueLeft, valueRight, pruntime );
   case token::eOperatorLessThan:          return less( valueLeft, valueRight, pruntime );
   case token::eOperatorLessThanEqual:     return less_equal( valueLeft, valueRight, pruntime );
   case token::eOperatorGreaterThan:       return greater( valueLeft, valueRight, pruntime );
   case token::eOperatorGreaterThanEqual:  return greater_equal( valueLeft, valueRight, pruntime );
   case token::eOperatorLogicalAnd:        return logical_and( valueLeft, valueRight, pruntime );
   case token::eOperatorLogicalOr:         return logical_or( valueLeft, valueRight, pruntime );
   case token::eOperatorBitwiseAnd:        return bitwise_and( valueLeft, valueRight, pruntime );
   case token::eOperatorBitwiseOr:         return bitwise_or( valueLeft, valueRight, pruntime );
   case token::eOperatorBitwiseXor:        return bitwise_xor( valueLeft, valueRight, pruntime );
   case token::eOperatorLeftShift:         return left_shift( valueLeft, valueRight, pruntime );
   case token::eOperatorRightShift:        return right_shift( valueLeft, valueRight, pruntime );
   default: break;
   }

   std::string stringOperator( token::operator_s( uOperator ) );
   if( pruntime != nullptr ) { pruntime->add( "[evaluate_operator_g] - Unsupported operator: " + stringOperator, tag_error{} ); }
   throw std::invalid_argument( "Unsupported operator: " + stringOperator );
}

// ----------------------------------------------------------------------------
// ## Method call, shared by both modes (not templated on mode, so the big
//    dispatch is compiled once per stack type)
// ----------------------------------------------------------------------------

/** --------------------------------------------------------------------------- call_method_s
 * @brief Calls a registered method using arguments popped from a stack.
 * @tparam STACK The stack container type used to supply arguments and store results.
 * @param pmethod_ The metadata and entry point for the method to invoke.
 * @param token_ The token containing the method name and argument count.
 * @param runtime_ The runtime context used by methods that require runtime access.
 * @param stackValue The stack from which arguments are popped and return values are pushed.
 * @param vectorArguments The vector populated with the method arguments.
 * @return A pair indicating whether the call succeeded and providing an error message when it failed.
 */
template<typename STACK>
std::pair<bool, std::string> token::call_method_s( const method* pmethod_, const token& token_, runtime& runtime_, STACK& stackValue, vector_transport<value>& vectorArguments )
{
   const auto stringMethod = token_.get_name();
   std::pair<bool, std::string> result_ = { true, "" };

   vectorArguments.clear();

   // ## Determine how many arguments to pop from the stack. Varargs methods use the
   //    count stamped into the token by compile_s, fixed arity methods use in_count().
   unsigned uCount;
   if( pmethod_->flags() & method::eFlagVarArgs )
   {
      uCount = token_.get_arg_count();
      if( uCount < pmethod_->in_count() )
      {
         return { false, "[calculate_s] - Too few arguments for varargs method: " + std::string(stringMethod)
                  + " - minimum: " + std::to_string(pmethod_->in_count())
                  + ", got: " + std::to_string(uCount) };
      }
   }
   else
   {
      uCount = pmethod_->in_count();
   }

   if( runtime_.is_debug() == true )
   {
      if( stackValue.size() < uCount )
      {
         return { false, "[calculate_s] - Not enough arguments for method: " + std::string(stringMethod) + " - expected: " + std::to_string(uCount) + ", got: " + std::to_string(stackValue.size()) };
      }
   }

   for( unsigned u = 0; u < uCount; u++ )
   {
      if( stackValue.empty() == true ) break;
      vectorArguments.push_back( std::move( stackValue.top() ) );
      stackValue.pop();
   }

   const method::arguments spanArgument(vectorArguments.data(), vectorArguments.size());

   if( pmethod_->is_runtime() == false )                                       // default methods (no runtime), with or without varargs
   {
      if( pmethod_->out_count() == 0 )
      {
         value valueResult;
         result_ = reinterpret_cast<method::method_0>(pmethod_->m_pmethod)( spanArgument );
         if( result_.first == true ) { stackValue.push( std::move( valueResult ) ); }
      }
      else if( pmethod_->out_count() == 1 )                                    // single return value
      {
         value valueResult;
         result_ = reinterpret_cast<method::method_1>(pmethod_->m_pmethod)( spanArgument, &valueResult );
         if( result_.first == true ) { stackValue.push( std::move( valueResult ) ); }
      }
      else if( pmethod_->out_count() > 1 )                                     // multiple return values, push them all onto the stack
      {
         vector_local<value, 8> vectorReturn;
         result_ = reinterpret_cast<method::method_2>(pmethod_->m_pmethod)( spanArgument, &vectorReturn );
         if( result_.first == true ) { for( auto& valueReturn : vectorReturn ) stackValue.push( std::move( valueReturn ) ); }
      }
      {
         vector_local<value, 8> vectorReturn;
         result_ = reinterpret_cast<method::method_2>(pmethod_->m_pmethod)( spanArgument, &vectorReturn );
         if( result_.first == true ) { for( auto& valueReturn : vectorReturn ) stackValue.push( std::move( valueReturn ) ); }
      }
   }
   else                                                                        // method needs runtime, maybe to find global data
   {
      if( pmethod_->out_count() == 0 )
      {
         result_ = reinterpret_cast<method::method_runtime_0>(pmethod_->m_pmethod)( &runtime_, spanArgument );
      }
      else if( pmethod_->out_count() == 1 )
      {
         value valueResult;
         result_ = reinterpret_cast<method::method_runtime_1>(pmethod_->m_pmethod)( &runtime_, spanArgument, &valueResult );
         if( result_.first == true ) { stackValue.push( std::move( valueResult ) ); }
      }
      else if( pmethod_->out_count() > 1 )
      {
         vector_local<value, 8> vectorReturn;
         result_ = reinterpret_cast<method::method_runtime_2>(pmethod_->m_pmethod)( &runtime_, spanArgument, &vectorReturn );
         if( result_.first == true ) { for( auto& valueReturn : vectorReturn ) stackValue.push( std::move( valueReturn ) ); }
      }
   }

   if( result_.first == false ) { return { false, "[calculate_s] - Method call failed: " + std::string(stringMethod) + " - " + result_.second }; }

   return { true, "" };
}

// ----------------------------------------------------------------------------
// ## calculate, one implementation, two modes
// ----------------------------------------------------------------------------

/** ---------------------------------------------------------------------------
 * @brief Calculates the result of postfix tokens using runtime context
 *
 * @tparam OPTIMIZE false: tokens are never modified (safe to share between threads).
 *                  true:  variable index and operator code are cached in the tokens on first use.
 *
 * Same behaviour as before for both modes, with these differences:
 *  - operands are moved instead of copied
 *  - assignment variable name is a string_view into the token (no allocation)
 *  - variable values are copied once into the stack (was twice)
 */
template<bool OPTIMIZE>
std::pair<bool, std::string> token::calculate_t_s( const std::vector<token>& vectorToken, vector_local<value, 8>* pvectorReturn, runtime& runtime_ )
{
   vector_local<value, 16> vectorArguments;
   stack_local<value, 16> stackValue;
   std::string_view stringAssignVariable;                                      // tokens outlive this call, no copy needed

   for( const auto& token_ : vectorToken )
   {
      switch( token_.get_token_type() )
      {
      case token::token_type_s("OPERATOR"):
         {
            uint32_t uOperator = eOperatorNone;
            bool bAssign;                                                      // "="
            bool bCompound = false;                                            // += *= ...

            if constexpr(OPTIMIZE == true)                                   // OPTIMIZE mode caches the operator code in the token, so it is only looked up once
            {
               if( token_.is_indexed() == false ) { token_.set_variable_index( static_cast<int>( token::operator_s( token_.get_name() ) ) ); } // resolve once
               uOperator = token_.get_index();
               bAssign = ( uOperator == eOperatorAssign );
               bCompound = is_compound_operator_g(uOperator);
            }
            else
            {
               const auto stringOperator = token_.get_name();
               bAssign = (stringOperator == "=");
               if(bAssign == false && is_compound_assign_g(stringOperator) == true)
               {
                  uOperator = token::operator_s(stringOperator);             // only for compound operators, plain operators keep the string dispatch
                  bCompound = true;
               }
            }

            // ## Compound assignment operators are special, they need to read the variable value, apply the operator, and write it back
            if(bCompound == true)                                            // x += value  ->  add_assign( "x", value )
            {
               if(stackValue.empty()) { return { false, "[calculate_s] - Not enough values on stack for assignment operator" }; }
               if(stringAssignVariable.empty() == true) { assert(false); return { false, "[calculate_s] - No variable name for assignment" }; }

               value valueRight = std::move(stackValue.top());
               stackValue.pop();
               value valueName{ std::string(stringAssignVariable) };          // braces, "value valueName( std::string( x ) )" would be parsed as a function declaration

               value valueResult = evaluate_compound_g(uOperator, valueName, valueRight, &runtime_);
               if(valueResult.is_null() == true) { return { false, "[calculate_s] - Compound assignment failed for variable: " + std::string(stringAssignVariable) }; }
               stackValue.push(std::move(valueResult));                       // result is the new value of the variable
               stringAssignVariable = {};
               continue;
            }

            // ## Assignment operator is special, it needs to write the variable value
            if( bAssign == true )                                              // special case for assignment
            {
               if( stackValue.empty() ) { return { false, "[calculate_s] - Not enough values on stack for assignment operator" }; }
               if( stringAssignVariable.empty() == true )
               {                                                                                   assert(false);
                  return { false, "[calculate_s] - No variable name for assignment" };
               }

               runtime_.set_variable( stringAssignVariable, stackValue.top() );// set variable
               stackValue.pop();
               stringAssignVariable = {};                                      // clear name, there may be more assignments in the script
               continue;
            }

            if( stackValue.size() < 2 )
            {
               return { false, "[calculate_s] - Not enough values on stack for operator: " + std::string(token_.get_name()) };
            }

            value valueRight = std::move( stackValue.top() );                 // right operand
            stackValue.pop();
            value& valueLeft = stackValue.top();                              // left operand stays in place, result overwrites it

            if constexpr( OPTIMIZE == true )                                  // 
            {
               if( evaluate_fast_g( uOperator, valueLeft, valueRight ) == false )
               {
                  valueLeft = evaluate_operator_g( uOperator, valueLeft, valueRight, &runtime_ );
               }
            }
            else
            {
               valueLeft = evaluate_operator_g( token_.get_name(), valueLeft, valueRight, &runtime_ );
            }
         }
         break;
      case token::token_type_s("VALUE"):
         stackValue.push( token_.as_value() );
         break;
      case token::token_type_s("VARIABLE"):
         {
            const auto stringVariable = token_.get_name();

            if( token_.is_assign() == true )                                   // value is assigned when the assign operator is processed
            {
               stringAssignVariable = stringVariable;
               break;
            }

            int iIndex; // index of the variable in the runtime, or -1 if not found
            if constexpr(OPTIMIZE == true)                                    // OPTIMIZE mode caches the variable index in the token, so it is only looked up once
            {
               if( token_.is_indexed() == true )
               {
                  iIndex = static_cast<int>( token_.get_index() );                                 assert( static_cast<size_t>( iIndex ) < runtime_.m_vectorVariable.size() && runtime_.m_vectorVariable[iIndex].first == stringVariable ); // cache is only valid for the same variable layout
               }
               else
               {
                  iIndex = runtime_.find_variable( stringVariable );
                  if( iIndex >= 0 ) { token_.set_variable_index( iIndex ); }
               }
            }
            else
            {
               iIndex = runtime_.find_variable( stringVariable );
            }

            if( iIndex >= 0 )
            {
               stackValue.push( value( runtime_.get_variable( iIndex ) ) );    // one copy, straight into the stack
            }
            else
            {
               // ## try to find variable using callback
               value::variant_t variantValue;
               if( runtime_.find_value( stringVariable, &variantValue ) == false )
               {
                  return { false, "[calculate_s] - Variable not found: " + std::string(stringVariable) };
               }
               stackValue.push( value( std::move( variantValue ) ) );
            }
         }
         break;
      case token::token_type_s("FUNCTION"):
         {
            const method* pmethod_ = nullptr;

            if constexpr(OPTIMIZE == true)                                    // OPTIMIZE mode caches the method pointer in the token, so it is only looked up once
            {
               if(token_.is_indexed() == true)                                // location cached by an earlier run
               {
                  pmethod_ = runtime_.get_method(token_.get_index());                                // same contract as cached variable indexes: same method groups as when cached
                  assert(token_.get_function_type() != 0 || *pmethod_ == token_.get_name());
               }
               else
               {
                  uint32_t uLocation = 0;
                  if(token_.get_function_type() == 0) { pmethod_ = runtime_.find_method(token_.get_name(), &uLocation); }
                  else if(token_.get_function_type() & eFunctionNamespace) { pmethod_ = runtime_.find_method(token_.get_name(), tag_namespace{}, &uLocation); }
                  if(pmethod_ != nullptr) { token_.set_variable_index(static_cast<int>(uLocation)); }  // only found methods are cached
               }
            }
            else
            {
               if(token_.get_function_type() == 0) { pmethod_ = runtime_.find_method(token_.get_name()); }
               else if(token_.get_function_type() & eFunctionNamespace) { pmethod_ = runtime_.find_method(token_.get_name(), tag_namespace{}); }
            }

            if( pmethod_ == nullptr ) { return { false, "[calculate_s] - Method not found: " + std::string(token_.get_name()) }; }

            auto result_ = call_method_s( pmethod_, token_, runtime_, stackValue, vectorArguments );
            if( result_.first == false ) { return result_; }
         }
         break;
      case token::token_type_s("SEPARATOR"):
         {
            char iCharacter = token_.get_name()[0];
            if( iCharacter == ';' ) { stackValue.clear(); }                    // ',' does nothing
         }
         break;
      }
   }

   if( pvectorReturn != nullptr )
   {
      // loop from stack and put all values in vector
      while( stackValue.empty() == false )
      {
         pvectorReturn->push_back( std::move( stackValue.top() ) );
         stackValue.pop();
      }
   }

   return { true, "" };
}

// ----------------------------------------------------------------------------
// ## Public entry points
// ----------------------------------------------------------------------------

// @API [tag: expression, calculate] [description: Calculate postfix expression tokens in default or optimized mode] [jump: calculate__]

/// default, tokens are not modified
std::pair<bool, std::string> token::calculate_s( const std::vector<token>& vectorToken, vector_local<value, 8>* pvectorReturn, runtime& runtime_, tag_default )
{
   return calculate_t_s<false>( vectorToken, pvectorReturn, runtime_ );
}

/// optimized, caches lookups in the tokens (not for tokens shared between threads, or runtimes with different variable layout)
std::pair<bool, std::string> token::calculate_s( const std::vector<token>& vectorToken, vector_local<value, 8>* pvectorReturn, runtime& runtime_, tag_optimize )
{
   return calculate_t_s<true>( vectorToken, pvectorReturn, runtime_ );
}

_GD_EXPRESSION_END
