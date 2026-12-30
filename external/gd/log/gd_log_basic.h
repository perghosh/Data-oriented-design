// @FILE [tag: log, basic] [description: Basic compile-time filtered argument logger] [type: header] [name: gd_log_basic.h]

/**
 * @file gd_log_basic.h
 * @brief Small argument-based logger with compile-time severity filtering.
 * 
 * jump table — double-click a marker, then Ctrl+F3 / F3 to jump.
 *
 *   logger__              Logger class, basic_logger is a small logger that uses compile-time severity filtering
 *   severity__            Severity related information, severity is the level logger use to filter messages
 *
 * A message is assembled in a 256-byte inline arguments buffer. At the end of the expression,
 * the message is copied into heap-owned storage and can be delivered to a host callback.
 *
 * @code
 * gd::log::basic_logger<gd::log::severity::warning> loggerBasic;
 * loggerBasic.set_callback([](const gd::argument::arguments& argumentsMessage) {
 *    // Render argumentsMessage in the host application.
 * });
 * loggerBasic.log<gd::log::severity::warning>() << "request" << 42;
 * loggerBasic.log<gd::log::severity::warning>("request", 42); // same typed values, one call
 * loggerBasic.dump();
 *
 * loggerBasic.error().field("action", std::string{"write"}) << "failed";
 * @endcode
 *
 * Thread-safe mode is selected at compile time with the third template argument:
 *
 * @code
 * gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;
 * loggerThreadSafe.set_dump_interval(100);
 * loggerThreadSafe.log<gd::log::severity::error>() << "concurrent";
 * @endcode
 *
 * The second template argument removes all logger storage and message processing:
 *
 * @code
 * gd::log::basic_logger<gd::log::severity::fatal, false> loggerDisabled;
 * loggerDisabled.log<gd::log::severity::fatal>() << "disabled";
 * @endcode
 */

#pragma once

#include "../gd_arguments.h"

#include <concepts>
#include <cstddef>
#include <format>
#include <functional>
#include <mutex>
#include <sstream>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace gd::log
{

/// @brief Severity levels used by the basic logger.
/// @details Levels are ordered from least to most severe, with larger values
/// representing more severe events.
/// @API [tag: severity] [jump: severity__]
enum class severity : unsigned char
{
   verbose,      ///< Detailed diagnostic output.
   debug,        ///< Debugging information intended for development.
   information,  ///< General operational information.
   warning,      ///< A potentially harmful or unexpected condition.
   error,        ///< An error that may require intervention.
   fatal,        ///< A critical error that prevents continued operation.
};


 /// @brief Return a stable name for a severity.
constexpr std::string_view severity_name_g(severity eSeverity);

template<severity eMinimumSeverity = severity::verbose, bool bEnabled = true, bool bThread = false>
class basic_logger;

template<typename LOGGER, severity eMessageSeverity>
class message;

template<typename LOGGER>
class basic_logger_message;

/// @brief Name for a field added with print or println, for example `print(gd::log::key("user"), "id {}", 5)`.
struct key { std::string_view m_stringName; };

/// @brief Marker that starts stream formatting: `log<severity::error>() << gd::log::stream() << 1 << 2;`. Optional field name.
struct stream { std::string_view m_stringName = {}; };

/** ----------------------------------------------------------------------------
 * @brief Middle object that collects `operator<<` values into one text and adds it to the message when destroyed.
 * @tparam MESSAGE message builder that receives the text
 * @tparam bEnabled false makes the object do nothing so disabled severities cost nothing
 */
template<typename MESSAGE, bool bEnabled = true>
class stream_buffer
{
public:
   stream_buffer(MESSAGE& message_, std::string_view stringName): m_pmessage(&message_), m_stringName(stringName) {}
   stream_buffer(const stream_buffer&) = delete;
   stream_buffer& operator=(const stream_buffer&) = delete;

   ~stream_buffer()
   {
      if constexpr( bEnabled == true )
      {
         try
         {
            const std::string stringText = m_ostream.str();
            if( m_stringName.empty() == true ) m_pmessage->append(stringText);
            else m_pmessage->field(m_stringName, stringText);
         }
         catch( ... ) {}
      }
   }

   /// @brief Stream any value that has operator<< for std::ostream, or an ostringstream.
   template<typename VALUE>
   stream_buffer& operator<<(VALUE&& value_)
   {
      if constexpr( bEnabled == true )
      {
         if constexpr( std::same_as<std::remove_cvref_t<VALUE>, std::ostringstream> ) m_ostream << value_.str();
         else m_ostream << std::forward<VALUE>(value_);
      }
      return *this;
   }

private:
   MESSAGE* m_pmessage;
   std::string_view m_stringName;
   std::conditional_t<bEnabled, std::ostringstream, std::monostate> m_ostream;
};

/**
 * @brief Specialize to log a type that has no to_string() member, for example a type you don't own.
 * @tparam VALUE custom value type, without cv or reference qualifiers
 *
 * @code
 * template<>
 * struct gd::log::value_adapter<MyType>
 * {
 *    static std::string convert(const MyType& value_) { return value_.name(); }
 * };
 * @endcode
 */
template<typename VALUE>
struct value_adapter {};

/** --------------------------------------------------------------------------
 * @brief Converts a severity name to a severity value for string-based logger access.
 * @tparam LOGGER logger type, may be specialized for application-specific names
 @API [tag: severity] [jump: severity__] */
template<typename LOGGER>
struct severity_mapper
{
   /**
    * @brief Map an application or configuration severity name to a severity value.
    * @param stringSeverity severity name to resolve
    * @return matching severity, or information for an unrecognized name
    */
   static constexpr severity map(std::string_view stringSeverity)
   {
      if( stringSeverity == "verbose"     || stringSeverity == "VERBOSE" )       return severity::verbose;
      if( stringSeverity == "debug"       || stringSeverity == "DEBUG" )         return severity::debug;
      if( stringSeverity == "information" || stringSeverity == "INFORMATION" )   return severity::information;
      if( stringSeverity == "warning"     || stringSeverity == "WARNING" )       return severity::warning;
      if( stringSeverity == "error"       || stringSeverity == "ERROR" )         return severity::error;
      if( stringSeverity == "fatal"       || stringSeverity == "FATAL" )         return severity::fatal;
      return severity::information;
   }
};

namespace internal
{

/**
 * @brief Turn a value into what gets stored: value_adapter result, to_string() result, or the value itself.
 * @param value_ value passed to the logger
 * @return converted value, or value_ unchanged
 */
template<typename VALUE>
decltype(auto) loggable(VALUE&& value_)
{
   using adapter_type = value_adapter<std::remove_cvref_t<VALUE>>;
   using value_type = std::remove_cvref_t<VALUE>;

   if constexpr( requires { adapter_type::convert(value_); } ) return adapter_type::convert(value_);
   else if constexpr( requires { value_.to_string(); } ) return value_.to_string();
   else if constexpr( std::same_as<value_type, bool> || requires(gd::argument::arguments& argumentsValue) { argumentsValue.append(std::forward<VALUE>(value_)); } ) return std::forward<VALUE>(value_);
   else if constexpr( std::same_as<value_type, std::ostringstream> ) return value_.str();
   else if constexpr( requires(std::ostringstream& ostreamValue, VALUE&& streamValue) { ostreamValue << std::forward<VALUE>(streamValue); } )
   {
      std::ostringstream ostreamValue;
      ostreamValue << value_;
      return ostreamValue.str();
   }
   else return std::forward<VALUE>(value_);
}

/// @brief Accept values supported by the argument buffer, including native booleans.
template<typename VALUE>
concept basic_value = std::same_as<std::remove_cvref_t<VALUE>, bool> || requires(gd::argument::arguments& argumentsValue, VALUE&& value_)
{
   argumentsValue.append(loggable(std::forward<VALUE>(value_)));
};

/**
 * @brief Append a positional value without promoting bool to an integer.
 * @tparam VALUE value type supported by the argument buffer
 * @param argumentsMessage destination buffer
 * @param value_ value to append
 */
template<basic_value VALUE>
void append_value(gd::argument::arguments& argumentsMessage, VALUE&& value_)
{
   if constexpr( std::same_as<std::remove_cvref_t<VALUE>, bool> )
   {
      const bool bValue = value_;
      argumentsMessage.append(gd::argument::arguments::eTypeNumberBool,
         reinterpret_cast<gd::argument::arguments::const_pointer>(&bValue), sizeof(bool));
   }
   else argumentsMessage.append(loggable(std::forward<VALUE>(value_)));
}

/** ---------------------------------------------------------------------------
 * @brief Requires a value to support appending with a field name.
 * @tparam VALUE type accepted by gd::argument::arguments::append
 */
template<typename VALUE>
concept basic_field_value = requires(gd::argument::arguments& argumentsValue, VALUE&& value_)
{
   argumentsValue.append(std::string_view{}, loggable(std::forward<VALUE>(value_)));
};

/** ---------------------------------------------------------------------------
 * @brief Provides logger-owned storage when logging is enabled.
 *
 * The primary template is empty, eliminating runtime logging data when
 * @p bEnabled is false.
 *
 * @tparam bEnabled whether retained messages and dump settings are stored
 */
template<bool bEnabled>
struct messages {};

/** ---------------------------------------------------------------------------
 * @brief Stores the argument buffer for an enabled logger.
 @CLASS [tag: log] [pattern: container] */
template<>
struct messages<true>
{
   using callback_type = std::function<void(const gd::argument::arguments&)>;

   /// Return the retained messages for host-controlled inspection.
   std::vector<gd::argument::arguments>& get_messages() { return m_vectorMessage; }
   /// Return the retained messages for host-controlled inspection.
   const std::vector<gd::argument::arguments>& get_messages() const { return m_vectorMessage; }
   /// Return the host callback used by dump operations.
   callback_type callback() const { return m_callbackDump; }
   /// Set the host callback used by dump operations.
   void set_callback(callback_type callbackDump) { m_callbackDump = std::move(callbackDump); }
   /// Return the configured automatic dump interval, or zero when automatic dumping is disabled.
   std::size_t interval() const { return m_uDumpInterval; }
   /// Set the configured automatic dump interval.
   void set_interval(std::size_t uMessageCount) { m_uDumpInterval = uMessageCount; }
   /// Return the number of retained messages.
   std::size_t size() const { return m_vectorMessage.size(); }
   /// Remove all retained messages.
   void clear() { m_vectorMessage.clear(); }
   /// Append a completed message.
   void append(const gd::argument::arguments& argumentsMessage) { m_vectorMessage.emplace_back(argumentsMessage); }
   /// Copy retained messages into a snapshot.
   void snapshot(std::vector<gd::argument::arguments>& vectorMessage) const { vectorMessage = m_vectorMessage; }
   /// Exchange retained messages with a snapshot container.
   void swap(std::vector<gd::argument::arguments>& vectorMessage) { m_vectorMessage.swap(vectorMessage); }

   std::vector<gd::argument::arguments> m_vectorMessage; ///< heap-owned retained messages
   callback_type m_callbackDump;                         ///< host callback used by dump operations
   std::size_t m_uDumpInterval = 0;                      ///< zero disables automatic dumping
};

/** ---------------------------------------------------------------------------
 * @brief Provides per-message argument storage when logging is enabled.
 *
 * The primary template is empty, eliminating message storage when
 * @p bEnabled is false.
 *
 * @tparam bEnabled whether the message expression buffer is stored
 */
template<bool bEnabled>
struct message_data
{
};

/** ---------------------------------------------------------------------------
 * @brief Stores the argument buffer for an enabled message.
 */
template<>
struct message_data<true>
{
   /// Append one or more values to the inline argument buffer.
   template<typename... ARGUMENTS>
   gd::argument::arguments_local<256>& append(ARGUMENTS&&... arguments)
   {
      m_argumentsMessage.append(std::forward<ARGUMENTS>(arguments)...);
      return m_argumentsMessage;
   }

   /// Append a named variant value to the inline argument buffer.
   gd::argument::arguments_local<256>& append_argument(std::string_view stringName, const gd::variant_view& variantValue)
   {
      m_argumentsMessage.append_argument(stringName, variantValue);
      return m_argumentsMessage;
   }

   /// Append a positional value with the logger's native boolean handling.
   template<basic_value VALUE>
   void append_value(VALUE&& value_)
   {
      internal::append_value(m_argumentsMessage, std::forward<VALUE>(value_));
   }

   /// Return the completed inline argument buffer.
   const gd::argument::arguments_local<256>& arguments() const { return m_argumentsMessage; }

   gd::argument::arguments_local<256> m_argumentsMessage; ///< 256-byte expression buffer
};

/** ---------------------------------------------------------------------------
 * @brief Provides per-logger mutex storage when thread-safe logging is enabled.
 *
 * The primary template is empty, eliminating mutex state when thread-safe mode
 * is disabled.
 *
 * @tparam bThread whether logger operations are synchronized with a mutex
 */
template<bool bThread>
struct mutex_data
{
};

template<>
struct mutex_data<true>
{
   /// Return the mutex guarding retained logger state.
   std::mutex& mutex() const { return m_mutex; }

   mutable std::mutex m_mutex; ///< protects retained messages and dump settings
};

// ============================================================================ dump_data

/** ---------------------------------------------------------------------------
 * @brief Provides dump re-entry state and optional dump locking.
 *
 * @tparam bThread whether dump operations are serialized across threads
 */
template<bool bThread>
struct dump_data
{
   bool m_bDumping = false; ///< true while a snapshot callback is running
};

template<>
struct dump_data<true>
{
   /// Return the recursive mutex that serializes dump operations.
   std::recursive_mutex& mutex() const { return m_mutexDump; }

   mutable std::recursive_mutex m_mutexDump; ///< serializes dump operations
   bool m_bDumping = false;                   ///< true while a snapshot callback is running
};

}

/** ----------------------------------------------------------------------------
 * @brief Builds one log message from one expression and stores it when destroyed.
 *
 * Values remain typed inside gd::argument::arguments instead of being formatted by the logger.
 * The host callback decides how each value is rendered.
 *
 * @tparam LOGGER logger that owns the completed message
 * @tparam eMessageSeverity compile-time severity of the message
 @CLASS [tag: log] [pattern: value] */
template<typename LOGGER, severity eMessageSeverity>
class message
{
   template<severity, bool, bool> friend class basic_logger;

public:
   /**
    * @brief Construct a message attached to a basic logger and add its compile-time severity metadata.
    * @param logger_ logger receiving the completed message
    */
   explicit message(LOGGER& logger_);
   /**
    * @brief Store an active message unless it was cancelled or disabled.
    * @details Callback exceptions are caught so destruction remains exception-safe.
    */
   ~message();

   /// @brief Builders cannot be copied or moved; only the original builder can commit.
   /// @{
   message(const message&) = delete;
   message& operator=(const message&) = delete;
   message(message&&) = delete;
   message& operator=(message&&) = delete;
   /// @}

   /**
    * @brief Append one typed value to the message.
    * @param value_ value supported by gd::argument::arguments
    * @return reference to this builder
    */
   template<typename VALUE> requires internal::basic_value<VALUE>
   message& append(VALUE&& value_);

   /// @brief Start stream formatting, values after this are collected into one text value.
   auto operator<<(const stream& stream_) { return stream_buffer<message, enabled_s>(*this, stream_.m_stringName); }

   /// @brief Append text formatted like std::print.
   template<typename... ARGS>
   message& print(std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if constexpr( enabled_s == true ) m_messagedata.append(std::string_view(std::format(formatString, std::forward<ARGS>(args_)...)));
      return *this;
   }

   /// @brief Append a named text formatted like std::print.
   template<typename... ARGS>
   message& print(const key& key_, std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if constexpr( enabled_s == true ) m_messagedata.append(key_.m_stringName, std::string_view(std::format(formatString, std::forward<ARGS>(args_)...)));
      return *this;
   }

   /// @brief Append text formatted like std::println, a newline is added.
   template<typename... ARGS>
   message& println(std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if constexpr( enabled_s == true ) m_messagedata.append(std::string_view(std::format(formatString, std::forward<ARGS>(args_)...) + '\n'));
      return *this;
   }

   /// @brief Append a named text formatted like std::println, a newline is added.
   template<typename... ARGS>
   message& println(const key& key_, std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if constexpr( enabled_s == true ) m_messagedata.append(key_.m_stringName, std::string_view(std::format(formatString, std::forward<ARGS>(args_)...) + '\n'));
      return *this;
   }

   /**
    * @brief Append a named typed value to the message.
    * @param stringName name copied into the message during the call
    * @param value_ value supported by gd::argument::arguments
    * @return reference to this builder
    */
   template<typename VALUE> requires internal::basic_field_value<VALUE>
   message& field(std::string_view stringName, VALUE&& value_);

   /**
    * @brief Append a named typed value using call-style builder syntax.
    * @tparam VALUE type accepted by gd::argument::arguments
    * @param stringName name exposed to the dump callback
    * @param value_ value to append
    * @return reference to this builder
    */
   template<typename VALUE> requires internal::basic_field_value<VALUE>
   message& operator()(std::string_view stringName, VALUE&& value_);

   /**
    * @brief Append one value using stream-style builder syntax.
    * @tparam VALUE type accepted by gd::argument::arguments
    * @param value_ value to append
    * @return reference to this builder
    */
   template<typename VALUE> requires internal::basic_value<VALUE>
   message& operator<<(VALUE&& value_);

   /**
    * @brief Append one value using comma-separated builder syntax.
    * @tparam VALUE type accepted by gd::argument::arguments
    * @param value_ value to append
    * @return reference to this builder
    */
   template<typename VALUE> requires internal::basic_value<VALUE>
   message& operator,(VALUE&& value_);

   /// @brief Append one value using assignment-style builder syntax.
   template<typename VALUE> requires internal::basic_value<VALUE>
   message& operator=(VALUE&& value_);

   /// @brief Append one value using addition-assignment syntax.
   template<typename VALUE> requires internal::basic_value<VALUE>
   message& operator+=(VALUE&& value_);

   /**
    * @brief Append name-value pairs to the message.
    * @details Field names are copied during the call.
    * @tparam NAME field name type convertible to std::string_view
    * @tparam VALUE field value type accepted by gd::argument::arguments
    * @tparam REST remaining name-value pairs
    */
   template<typename NAME, typename VALUE, typename... REST>
   requires std::convertible_to<NAME, std::string_view>
      && internal::basic_field_value<VALUE>
      && (sizeof...(REST) % 2 == 0)
   message& fields(NAME&& stringName, VALUE&& value_, REST&&... rest_);

   /**
    * @brief Append one named variant field using pair syntax.
    * @details The name is copied during the call; the pair must not already hold dangling views.
    * @param pairField name and value to append
    * @return reference to this builder
    */
   message& fields(std::pair<std::string_view, gd::variant_view> pairField);
   /// @brief Append two named variant fields in order, copying their names during the call.
   /// @see fields(std::pair<std::string_view, gd::variant_view>)
   message& fields(std::pair<std::string_view, gd::variant_view> pairField,
      std::pair<std::string_view, gd::variant_view> restPairField);

   /**
    * @brief Store the message immediately instead of waiting for destruction.
    */
   void commit();

   /**
    * @brief Discard this message when the builder is destroyed.
    */
   void cancel() noexcept;

private:
   /// @brief Whether logging is enabled for this message severity.
   static constexpr bool enabled_s = LOGGER::template is_enabled_s<eMessageSeverity>();

   LOGGER* m_plogger;                            ///< logger receiving the completed message
   internal::message_data<enabled_s> m_messagedata; ///< compile-time optional message buffer
   bool m_bActive = true;                        ///< false after commit or cancel
};

/** ----------------------------------------------------------------------------
 * @brief Minimal logger storing argument messages and delegating output to a host callback.
 *
 * @tparam eMinimumSeverity lowest severity accepted at compile time
 * @tparam bEnabled false removes logger and builder message storage
 * @tparam bThread true guards retained message state with a mutex
 *
 * @code
 * gd::log::basic_logger<gd::log::severity::warning> loggerBasic;
 * loggerBasic.set_callback([](const gd::argument::arguments& argumentsMessage) {
 *    // Render each typed value in the host application.
 * });
 * loggerBasic.log<gd::log::severity::information>() << "filtered";
 * loggerBasic.log<gd::log::severity::error>() << "failed" << 7;
 * @endcode
 *
 * @code
 * gd::log::basic_logger<gd::log::severity::verbose, true, true> loggerThreadSafe;
 * loggerThreadSafe.log<gd::log::severity::error>() << "concurrent";
 * @endcode
 @CLASS [tag: logger] [jump: logger__] */
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
class basic_logger
{
   template<typename LOGGER, severity> friend class message;
   template<typename LOGGER> friend class basic_logger_message;

public:
   using callback_type = std::function<void(const gd::argument::arguments&)>;
   using container_type = std::vector<gd::argument::arguments>;

   static constexpr bool enabled_s = bEnabled;                                ///< compile-time logging switch
   static constexpr bool thread_safe_s = bThread;                             ///< compile-time thread-safety switch
   static constexpr severity minimum_severity_s = eMinimumSeverity;           ///< compile-time severity threshold
   static constexpr std::string_view severity_key_s = "severity";            ///< first argument in every stored message

   basic_logger();
   ~basic_logger();

   /**
    * @brief Return whether a message severity is accepted by this logger type.
    * @tparam eMessageSeverity severity to test
    * @return true when logging is enabled and severity meets the compile-time threshold
    */
   template<severity eMessageSeverity>
   static constexpr bool is_enabled_s();

   /**
    * @brief Begin a compile-time severity message builder.
    * @tparam eMessageSeverity severity assigned to the message
    * @return builder that retains or discards values as the expression completes
    */
   template<severity eMessageSeverity>
   message<basic_logger, eMessageSeverity> log();

   /**
    * @brief Store one or more typed positional values in a single call.
    * @details Arguments are evaluated by the caller even when filtered. Use log_if_enabled_g for lazy values.
    * @tparam eMessageSeverity compile-time severity assigned to the message
    * @tparam VALUES types supported by gd::argument::arguments
    * @param values_ values to store, in order
    */
   template<severity eMessageSeverity, internal::basic_value... VALUES>
   requires (sizeof...(VALUES) > 0)
   void log(VALUES&&... values_)
   {
      if constexpr( is_enabled_s<eMessageSeverity>() ) log(eMessageSeverity, std::forward<VALUES>(values_)...);
   }

   /**
    * @brief Store one or more typed positional values with a runtime severity.
    * @details Values are stored only when accepted by the threshold. Automatic dump failures propagate to the caller.
    * @tparam VALUES types supported by gd::argument::arguments
    * @param eSeverity severity assigned to the message
    * @param values_ values to store, in order
    */
   template<internal::basic_value... VALUES>
   requires (sizeof...(VALUES) > 0)
   void log(severity eSeverity, VALUES&&... values_)
   {
      if constexpr( bEnabled == true )
      {
         if( eSeverity < eMinimumSeverity ) return;

         gd::argument::arguments_local<256> argumentsMessage;
         argumentsMessage.append(severity_key_s, static_cast<unsigned>(eSeverity));
         (internal::append_value(argumentsMessage, std::forward<VALUES>(values_)), ...);
         add_message(argumentsMessage);
      }
   }

   /**
    * @brief Begin a message using a runtime severity value.
    * @param eSeverity severity assigned to the completed message
    * @return runtime-severity message builder
    */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> operator[](severity eSeverity);

   /**
    * @brief Begin a message using a mapped severity name.
    * @param stringSeverity name resolved by severity_mapper
    * @return runtime-severity message builder
    */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> operator[](std::string_view stringSeverity);

   /** @brief Begin a verbose-severity message builder. */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> verbose();

   /** @brief Begin a debug-severity message builder. */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> debug();

   /** @brief Begin an information-severity message builder. */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> information();

   /** @brief Begin a warning-severity message builder. */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> warning();

   /** @brief Begin an error-severity message builder. */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> error();

   /** @brief Begin a fatal-severity message builder. */
   basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>> fatal();

   /**
    * @brief Set the callback used by dump operations.
    * @param callbackDump_ callback receiving each retained message; an empty callback disables dumping
    */
   void set_callback(callback_type callbackDump_);

   /**
    * @brief Set automatic dumping by retained message count.
    * @param uMessageCount zero disables automatic dumping; one dumps every message
    */
   void set_dump_interval(std::size_t uMessageCount);

   /**
    * @brief Return the configured automatic dump interval.
    * @return retained-message threshold, or zero when automatic dumping is disabled
    */
   std::size_t get_dump_interval() const;

   /**
    * @brief Dump retained messages through the configured callback.
    * @param bClear true removes the snapshot before invoking callbacks
    * @return number of messages delivered
    */
   std::size_t dump(bool bClear = true);

   /**
    * @brief Dump retained messages through a callback without changing the configured callback.
    * @param callbackDump_ callback receiving each retained message
    * @param bClear true removes the snapshot before invoking callbacks
    * @return number of messages delivered
    */
   std::size_t dump(callback_type callbackDump_, bool bClear = true);

   /**
    * @brief Remove all retained messages.
    */
   void clear();

   /**
    * @brief Return the number of retained messages.
    * @return current retained-message count
    */
   std::size_t size() const;

   /**
    * @brief Test whether no messages are retained.
    * @return true when the retained-message container is empty
    */
   bool empty() const;

   /**
    * @brief Return retained messages for host-controlled inspection.
    * @details In thread-safe mode, callers must synchronize external access if
    * returned references can be observed while other threads log.
    * @return const view of the heap-owned message container
    */
   const container_type& messages() const;

   /**
    * @brief Send a standalone arguments message with an explicit severity.
    * @param eSeverity severity assigned to the completed message
    * @param argumentsMessage completed message values
    */
   void send(severity eSeverity, const gd::argument::arguments& argumentsMessage);

   /** @brief Get a custom property by key. */
   gd::variant_view property_get( std::string_view stringKey ) const;

   /** @brief Set or replace a custom property. */
   void property_set( std::string_view stringKey, gd::variant_view value_ );

   /** @brief Remove a custom property by key. */
   void property_remove( std::string_view stringKey );

   /** @brief Test whether a custom property exists. */
   bool property_exists( std::string_view stringKey ) const;


public:
   /**
    * @brief Copy a completed inline message into the heap-owned message container.
    * @param argumentsMessage completed 256-byte inline message buffer
    */
   void add_message(const gd::argument::arguments& argumentsMessage);

   internal::messages<bEnabled> m_messages; ///< compile-time optional retained state
   internal::mutex_data<bThread> m_mutexdata; ///< compile-time optional mutex for retained state
   internal::dump_data<bThread> m_dumpdata; ///< re-entry guard and optional dump locking
   gd::argument::arguments m_argumentsProperty; ///< custom properties for logger
};

/** ----------------------------------------------------------------------------
 * @brief Invoke a builder only when its compile-time configuration accepts the severity.
 *
 * Unlike a no-op builder chain, this form also avoids evaluating values inside the callback.
 *
 * @tparam eMessageSeverity severity to test
 * @param logger_ logger receiving an accepted message
 * @param functionLog_ callback that receives an active builder
 *
 * @code
 * gd::log::log_if_enabled_g<gd::log::severity::debug>(loggerBasic, [](auto&& message_) {
 *    message_ << expensive_debug_text();
 * });
 * @endcode
 */
template<severity eMessageSeverity, severity eMinimumSeverity, bool bEnabled, bool bThread, typename FUNCTION>
void log_if_enabled_g(basic_logger<eMinimumSeverity, bEnabled, bThread>& logger_, FUNCTION&& functionLog_);

constexpr std::string_view severity_name_g(severity eSeverity)
{
   switch( eSeverity )
   {
   case severity::verbose: return "verbose";
   case severity::debug: return "debug";
   case severity::information: return "information";
   case severity::warning: return "warning";
   case severity::error: return "error";
   case severity::fatal: return "fatal";
   }

   return "";
}

/**
 * @brief Builds a log message whose severity is selected at runtime.
 *
 * The proxy applies the logger severity threshold, appends typed values, and
 * retains or discards the completed message in the same way as message.
 * The proxy is returned by basic_logger::operator[].
 *
 * @tparam LOGGER logger that owns the completed message
 * 
 @CLASS [tag: logging, message ] [jump: message__] */
template<typename LOGGER>
class basic_logger_message
{
public:
   /**
    * @brief Construct a runtime-severity message attached to a logger.
    * @param logger_ logger receiving the completed message
    * @param eSeverity runtime severity assigned to the completed message
    */
   explicit basic_logger_message(LOGGER& logger_, severity eSeverity): m_plogger(&logger_), m_eSeverity(eSeverity)
   {
      if constexpr( LOGGER::enabled_s == true )
      {
         if( static_cast<unsigned>(m_eSeverity) >= static_cast<unsigned>(LOGGER::minimum_severity_s) )
         {
            m_bActive = true;
            m_argumentsMessage.append(LOGGER::severity_key_s, static_cast<unsigned>(m_eSeverity));
         }
      }
   }

   /**
    * @brief Store an active message unless it was cancelled or disabled.
    * @details Callback exceptions are caught so destruction remains exception-safe.
    */
   ~basic_logger_message()
   {
      try { commit(); }
      catch( ... ) {}
   }

   /// @brief Builders cannot be copied or moved; only the original builder can commit.
   /// @{
   basic_logger_message(const basic_logger_message&) = delete;
   basic_logger_message& operator=(const basic_logger_message&) = delete;
   basic_logger_message(basic_logger_message&&) = delete;
   basic_logger_message& operator=(basic_logger_message&&) = delete;
   /// @}

   /**
    * @brief Append one typed value to the message.
    * @param value_ value supported by gd::argument::arguments
    * @return reference to this builder
    */
   template<typename VALUE> requires internal::basic_value<VALUE>
   basic_logger_message& append(VALUE&& value_)
   {
      if( m_bActive == true ) internal::append_value(m_argumentsMessage, std::forward<VALUE>(value_));
      return *this;
   }

   /// @brief Start stream formatting, values after this are collected into one text value.
   auto operator<<(const stream& stream_) { return stream_buffer<basic_logger_message>(*this, stream_.m_stringName); }

   /// @brief Append text formatted like std::print.
   template<typename... ARGS>
   basic_logger_message& print(std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if( m_bActive == true ) m_argumentsMessage.append(std::string_view(std::format(formatString, std::forward<ARGS>(args_)...)));
      return *this;
   }

   /// @brief Append a named text formatted like std::print.
   template<typename... ARGS>
   basic_logger_message& print(const key& key_, std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if( m_bActive == true ) m_argumentsMessage.append(key_.m_stringName, std::string_view(std::format(formatString, std::forward<ARGS>(args_)...)));
      return *this;
   }

   /// @brief Append text formatted like std::println, a newline is added.
   template<typename... ARGS>
   basic_logger_message& println(std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if( m_bActive == true ) m_argumentsMessage.append(std::string_view(std::format(formatString, std::forward<ARGS>(args_)...) + '\n'));
      return *this;
   }

   /// @brief Append a named text formatted like std::println, a newline is added.
   template<typename... ARGS>
   basic_logger_message& println(const key& key_, std::format_string<ARGS...> formatString, ARGS&&... args_)
   {
      if( m_bActive == true ) m_argumentsMessage.append(key_.m_stringName, std::string_view(std::format(formatString, std::forward<ARGS>(args_)...) + '\n'));
      return *this;
   }

   /// @brief Append a named typed value, copying the field name during the call.
   template<typename VALUE> requires internal::basic_field_value<VALUE>
   basic_logger_message& field(std::string_view stringName, VALUE&& value_)
   {
      if( m_bActive == true ) m_argumentsMessage.append(stringName, internal::loggable(std::forward<VALUE>(value_)));
      return *this;
   }

   /// @brief Append a named typed value using call-style builder syntax.
   template<typename VALUE> requires internal::basic_field_value<VALUE>
   basic_logger_message& operator()(std::string_view stringName, VALUE&& value_)
   {
      return field(stringName, std::forward<VALUE>(value_));
   }

   /// @brief Append one value using stream-style builder syntax.
   template<typename VALUE> requires internal::basic_value<VALUE>
   basic_logger_message& operator<<(VALUE&& value_) { return append(std::forward<VALUE>(value_)); }

   /// @brief Append one value using comma-separated builder syntax.
   template<typename VALUE> requires internal::basic_value<VALUE>
   basic_logger_message& operator,(VALUE&& value_) { return append(std::forward<VALUE>(value_)); }

   /**
    * @brief Append name-value pairs to the message.
    * @details Field names are copied during the call.
    * @tparam NAME field name type convertible to std::string_view
    * @tparam VALUE field value type accepted by gd::argument::arguments
    * @tparam REST remaining name-value pairs
    */
   template<typename NAME, typename VALUE, typename... REST>
   requires std::convertible_to<NAME, std::string_view>
      && internal::basic_field_value<VALUE>
      && (sizeof...(REST) % 2 == 0)
   basic_logger_message& fields(NAME&& stringName, VALUE&& value_, REST&&... rest_)
   {
      field(std::forward<NAME>(stringName), std::forward<VALUE>(value_));
      if constexpr( sizeof...(REST) > 0 ) fields(std::forward<REST>(rest_)...);
      return *this;
   }

   /// @brief Append one named variant field, copying its name during the call.
   /// @details The pair must not already hold dangling views.
   basic_logger_message& fields(std::pair<std::string_view, gd::variant_view> pairField)
   {
      if( m_bActive == true ) m_argumentsMessage.append_argument(pairField.first, pairField.second);
      return *this;
   }

   /// @brief Append two named variant fields in order, copying their names during the call.
   /// @see fields(std::pair<std::string_view, gd::variant_view>)
   basic_logger_message& fields(std::pair<std::string_view, gd::variant_view> pairField,
      std::pair<std::string_view, gd::variant_view> restPairField)
   {
      if( m_bActive == true )
      {
         m_argumentsMessage.append_argument(pairField.first, pairField.second);
         m_argumentsMessage.append_argument(restPairField.first, restPairField.second);
      }
      return *this;
   }

   /// @brief Append one value using assignment-style builder syntax.
   template<typename VALUE> requires internal::basic_value<VALUE>
   basic_logger_message& operator=(VALUE&& value_) { return append(std::forward<VALUE>(value_)); }

   /// @brief Append one value using addition-assignment syntax.
   template<typename VALUE> requires internal::basic_value<VALUE>
   basic_logger_message& operator+=(VALUE&& value_) { return append(std::forward<VALUE>(value_)); }

   /// @brief Store the message immediately instead of waiting for destruction.
   void commit()
   {
      if( m_bActive == false ) return;
      m_bActive = false;
      if constexpr( LOGGER::enabled_s == true ) m_plogger->add_message(m_argumentsMessage);
   }

   /**
    * @brief Discard this message when the builder is destroyed.
    *
    * @code
    * gd::log::basic_logger<gd::log::severity::verbose> loggerBasic;
    * (loggerBasic[gd::log::severity::warning] << "discarded").cancel();
    * @endcode
    */
   void cancel() noexcept { m_bActive = false; }

private:
   LOGGER* m_plogger;
   severity m_eSeverity;
   gd::argument::arguments_local<256> m_argumentsMessage;
   bool m_bActive = false;
};

/// @brief Construct a message attached to a basic logger and add its compile-time severity metadata.
template<typename LOGGER, severity eMessageSeverity>
message<LOGGER, eMessageSeverity>::message(LOGGER& logger_): m_plogger(&logger_)
{
   if constexpr( enabled_s == true )
   {
      m_messagedata.append(LOGGER::severity_key_s, static_cast<unsigned>(eMessageSeverity));
   }
}

/// @brief Destruct a message and store it unless it was cancelled or disabled.
template<typename LOGGER, severity eMessageSeverity>
message<LOGGER, eMessageSeverity>::~message()
{
   if( m_bActive == true )
   {
      try { commit(); }
      catch( ... ) {}
   }
}

template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::append(VALUE&& value_)
{
   if constexpr( enabled_s == true )
   {
      m_messagedata.append_value(std::forward<VALUE>(value_));
   }

   return *this;
}

/// @brief Append a named typed value to the message. ------------------------- field
template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_field_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::field(std::string_view stringName, VALUE&& value_)
{
   if constexpr( enabled_s == true )
   {
      m_messagedata.append(stringName, internal::loggable(std::forward<VALUE>(value_)));
   }

   return *this;
}

/// @brief Append a named typed value using call-style builder syntax. -------- operator()
template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_field_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::operator()(std::string_view stringName, VALUE&& value_)
{
   return field(stringName, std::forward<VALUE>(value_));
}

template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::operator<<(VALUE&& value_)
{
   return append(std::forward<VALUE>(value_));
}

/// @brief Append one value using assignment-style builder syntax. ----------- operator=
template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::operator=(VALUE&& value_)
{
   return append(std::forward<VALUE>(value_));
}

/// @brief Append one value using addition-assignment syntax. ---------------- operator+=
template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::operator+=(VALUE&& value_)
{
   return append(std::forward<VALUE>(value_));
}

/// @brief Append name-value pairs to the message. ---------------------------- fields
template<typename LOGGER, severity eMessageSeverity>
template<typename NAME, typename VALUE, typename... REST>
requires std::convertible_to<NAME, std::string_view>
   && internal::basic_field_value<VALUE>
   && (sizeof...(REST) % 2 == 0)
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::fields(NAME&& stringName, VALUE&& value_, REST&&... rest_)
{
   field(std::forward<NAME>(stringName), std::forward<VALUE>(value_));
   if constexpr( sizeof...(REST) > 0 ) fields(std::forward<REST>(rest_)...);
   return *this;
}

/// @brief Append one named variant field using pair syntax. ------------------- fields
template<typename LOGGER, severity eMessageSeverity>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::fields( std::pair<std::string_view, gd::variant_view> pairField)
{
   if constexpr( enabled_s == true ) m_messagedata.append_argument(pairField.first, pairField.second);
   return *this;
}

/// @brief Append two named variant fields in order, copying their names during the call.
template<typename LOGGER, severity eMessageSeverity>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::fields( std::pair<std::string_view, gd::variant_view> pairField, std::pair<std::string_view, gd::variant_view> restPairField)
{
   if constexpr( enabled_s == true )
   {
      m_messagedata.append_argument(pairField.first, pairField.second);
      m_messagedata.append_argument(restPairField.first, restPairField.second);
   }
   return *this;
}

/// @brief Append one value using comma-separated builder syntax. ------------- operator,
template<typename LOGGER, severity eMessageSeverity>
template<typename VALUE> requires internal::basic_value<VALUE>
message<LOGGER, eMessageSeverity>& message<LOGGER, eMessageSeverity>::operator,(VALUE&& value_)
{
   return append(std::forward<VALUE>(value_));
}

/// @brief Store the message immediately instead of waiting for destruction. -- commit
template<typename LOGGER, severity eMessageSeverity>
void message<LOGGER, eMessageSeverity>::commit()
{
   if( m_bActive == false ) return;
   m_bActive = false;
   if constexpr( enabled_s == true ) m_plogger->add_message(m_messagedata.arguments());
}

template<typename LOGGER, severity eMessageSeverity>
void message<LOGGER, eMessageSeverity>::cancel() noexcept { m_bActive = false; }

/// @brief Construct an empty logger. ---------------------------------------- basic_logger
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger<eMinimumSeverity, bEnabled, bThread>::basic_logger()
{
}

/// @brief Destroy the logger and deliver retained messages through the configured callback. -- ~basic_logger
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger<eMinimumSeverity, bEnabled, bThread>::~basic_logger()
{
   try { dump(); }
   catch( ... ) {}
}

/// @brief Return whether a message severity is accepted by this logger type. -- is_enabled_s
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
template<severity eMessageSeverity>
constexpr bool basic_logger<eMinimumSeverity, bEnabled, bThread>::is_enabled_s()
{
   if constexpr( bEnabled == false ) return false;
   return static_cast<unsigned>(eMessageSeverity) >= static_cast<unsigned>(eMinimumSeverity);
}

/// @brief Begin a compile-time severity message builder. --------------------- log
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
template<severity eMessageSeverity>
message<basic_logger<eMinimumSeverity, bEnabled, bThread>, eMessageSeverity>
basic_logger<eMinimumSeverity, bEnabled, bThread>::log()
{
   return message<basic_logger, eMessageSeverity>(*this);
}

/// @brief Begin a message using a runtime severity value. ------------------- operator[]
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::operator[](severity eSeverity)
{
   return basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>(*this, eSeverity);
}

/// @brief Begin a message using a mapped severity name. --------------------- operator[]
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::operator[](std::string_view stringSeverity)
{
   return operator[](severity_mapper<basic_logger<eMinimumSeverity, bEnabled, bThread>>::map(stringSeverity));
}

/// @brief Begin a verbose-severity message builder. --------------------------- verbose
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::verbose()
{
   return operator[](severity::verbose);
}

/// @brief Begin a debug-severity message builder. ---------------------------- debug
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::debug()
{
   return operator[](severity::debug);
}

/// @brief Begin an information-severity message builder. ---------------------- information
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::information()
{
   return operator[](severity::information);
}

/// @brief Begin a warning-severity message builder. --------------------------- warning
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::warning()
{
   return operator[](severity::warning);
}

/// @brief Begin an error-severity message builder. ---------------------------- error
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::error()
{
   return operator[](severity::error);
}

/// @brief Begin a fatal-severity message builder. ----------------------------- fatal
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
basic_logger_message<basic_logger<eMinimumSeverity, bEnabled, bThread>>
basic_logger<eMinimumSeverity, bEnabled, bThread>::fatal()
{
   return operator[](severity::fatal);
}

/// @brief Set the callback used by dump operations. ------------------------- set_callback
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::set_callback(callback_type callbackDump)
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         m_messages.set_callback(std::move(callbackDump));
      }
      else
      {
         m_messages.set_callback(std::move(callbackDump));
      }
   }
}

/// @brief Set automatic dumping by retained message count. ------------------- set_dump_interval
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::set_dump_interval(std::size_t uMessageCount)
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         m_messages.set_interval(uMessageCount);
      }
      else { m_messages.set_interval(uMessageCount);  }
   }
}

/// @brief Return the configured automatic dump interval. --------------------- get_dump_interval
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
std::size_t basic_logger<eMinimumSeverity, bEnabled, bThread>::get_dump_interval() const
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         return m_messages.interval();
      }
      else
      {
         return m_messages.interval();
      }
   }
   else return 0;
}

/** --------------------------------------------------------------------------- dump
 * @brief Dumps the logger's buffered messages using the configured callback. 
 * @tparam eMinimumSeverity The minimum severity level for messages accepted by the logger.
 * @tparam bEnabled Whether logging is enabled.
 * @tparam bThread Whether logging operations use thread synchronization.
 * @param bClear Whether to clear the buffered messages after dumping.
 * @return The number of messages dumped, or zero when logging is disabled.
 */
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
std::size_t basic_logger<eMinimumSeverity, bEnabled, bThread>::dump(bool bClear)
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         callback_type callbackDump;
         {
            std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
            callbackDump = m_messages.callback();
         }
         return dump(std::move(callbackDump), bClear);
      }
      else
      {
         return dump(m_messages.callback(), bClear);
      }
   }
   else return 0;
}

/** --------------------------------------------------------------------------- dump
 * @brief Dump a snapshot of retained messages through the supplied callback.
 *
 * The callback is invoked once for each message present when dumping begins.
 * Clearing exchanges the current retained container with the callback snapshot,
 * so messages added while callbacks are running remain retained. Dumps from
 * another thread wait for their turn; recursive dump attempts are ignored.
 *
 * If a callback throws during a clearing dump, the snapshot is not restored.
 *
 * @param callbackDump callback receiving each retained message; an empty callback dumps nothing
 * @param bClear whether to remove the snapshot before invoking callbacks
 * @return number of messages in the delivered snapshot, or zero when logging is
 * disabled or the callback is empty
 */
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
std::size_t basic_logger<eMinimumSeverity, bEnabled, bThread>::dump(callback_type callbackDump, bool bClear)
{
   if constexpr( bEnabled == true )
   {
      if( static_cast<bool>(callbackDump) == false ) return 0;

      struct guard
      {
         bool& m_bDumping;
         ~guard() noexcept { m_bDumping = false; }
      };

      container_type vectorMessage;

      if constexpr( bThread == true )
      {
         std::lock_guard<std::recursive_mutex> lockDump(m_dumpdata.mutex());
         if( m_dumpdata.m_bDumping == true ) return 0;

         m_dumpdata.m_bDumping = true;                                         // re-entry guard
         guard guardDumping{m_dumpdata.m_bDumping};

         {
            std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
            if( bClear == true ) m_messages.swap(vectorMessage);
            else m_messages.snapshot(vectorMessage);
         }

         for( const gd::argument::arguments& argumentsMessage : vectorMessage )
         {
            callbackDump(argumentsMessage);
         }

         return vectorMessage.size();
      }
      else
      {
         if( m_dumpdata.m_bDumping == true ) return 0;

         m_dumpdata.m_bDumping = true;
         guard guardDumping{m_dumpdata.m_bDumping};

         if( bClear == true ) m_messages.swap(vectorMessage);
         else m_messages.snapshot(vectorMessage);

         for( const gd::argument::arguments& argumentsMessage : vectorMessage )
         {
            callbackDump(argumentsMessage);
         }

         return vectorMessage.size();
      }
   }
   else { return 0; }
}

/// @brief Remove all retained messages. ------------------------------------- clear
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::clear()
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         m_messages.clear();
      }
      else
      {
         m_messages.clear();
      }
   }
}

/// @brief Return the number of retained messages. ---------------------------- size
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
std::size_t basic_logger<eMinimumSeverity, bEnabled, bThread>::size() const
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         return m_messages.size();
      }
      else
      {
         return m_messages.size();
      }
   }
   else return 0;
}

/// @brief Test whether no messages are retained. ----------------------------- empty
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
bool basic_logger<eMinimumSeverity, bEnabled, bThread>::empty() const
{
   return size() == 0;
}

/// @brief Return retained messages for host-controlled inspection. ----------- messages
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
const typename basic_logger<eMinimumSeverity, bEnabled, bThread>::container_type&
basic_logger<eMinimumSeverity, bEnabled, bThread>::messages() const
{
   if constexpr( bEnabled == true )
   {
      return m_messages.get_messages();
   }
   else
   {
      static const container_type vectorMessage_s;
      return vectorMessage_s;
   }
}

/// @brief Prepend severity metadata and retain a standalone argument buffer. -- send
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::send(severity eSeverity,
   const gd::argument::arguments& argumentsMessage)
{
   if constexpr( bEnabled == true )
   {
      if( static_cast<unsigned>(eSeverity) >= static_cast<unsigned>(eMinimumSeverity) )
      {
         gd::argument::arguments argumentsSent;
         argumentsSent.append(severity_key_s, static_cast<unsigned>(eSeverity));
         argumentsSent.append(argumentsMessage);
         add_message(argumentsSent);
      }
   }
}

/// @brief Get a custom property by key. -------------------------------- property_get
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
gd::variant_view basic_logger<eMinimumSeverity, bEnabled, bThread>::property_get(std::string_view stringKey) const
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         return m_argumentsProperty.get_variant_view(stringKey);
      }
      else
      {
         return m_argumentsProperty.get_variant_view(stringKey);
      }
   }
   else
   {
      return gd::variant_view();
   }
}

/// @brief Set or replace a custom property. ----------------------------------- property_set
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::property_set(std::string_view stringKey, gd::variant_view value_)
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         m_argumentsProperty.set(stringKey, value_);
      }
      else
      {
         m_argumentsProperty.set(stringKey, value_);
      }
   }
}

/// @brief Remove a custom property by key. ------------------------------------ property_remove
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::property_remove(std::string_view stringKey)
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         m_argumentsProperty.remove(stringKey);
      }
      else
      {
         m_argumentsProperty.remove(stringKey);
      }
   }
}

/// @brief Test whether a custom property exists. ------------------------------ property_exists
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
bool basic_logger<eMinimumSeverity, bEnabled, bThread>::property_exists(std::string_view stringKey) const
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
         return m_argumentsProperty.exists(stringKey);
      }
      else
      {
         return m_argumentsProperty.exists(stringKey);
      }
   }
   else
   {
      return false;
   }
}

/** --------------------------------------------------------------------------- add_message
 * @brief Adds a log message to the logger's message buffer and optionally dumps the buffered messages when the configured interval is reached. 
 * @tparam eMinimumSeverity The minimum severity level required for logging.
 * @tparam bEnabled Enables or disables log message handling.
 * @tparam bThread Enables thread-safe message handling using a mutex.
 * @param argumentsMessage The log message arguments to append to the message buffer.
 */
template<severity eMinimumSeverity, bool bEnabled, bool bThread>
void basic_logger<eMinimumSeverity, bEnabled, bThread>::add_message(const gd::argument::arguments& argumentsMessage)
{
   if constexpr( bEnabled == true )
   {
      if constexpr( bThread == true )
      {
         bool bDumpNow = false;
         {
            std::lock_guard<std::mutex> lock(m_mutexdata.mutex());
            m_messages.append(argumentsMessage);
            bDumpNow = (m_messages.interval() != 0 && m_messages.size() >= m_messages.interval());
         }
         if( bDumpNow == true ) dump();
      }
      else
      {
         m_messages.append(argumentsMessage);
         if( m_messages.interval() != 0 && m_messages.size() >= m_messages.interval() ) dump();
      }
   }
}

/** --------------------------------------------------------------------------- log_if_enabled_g
 * @brief Invoke a builder only when its compile-time configuration accepts the severity.
 * @tparam eMessageSeverity The severity of the message to log.
 * @tparam eMinimumSeverity The minimum severity level for messages accepted by the logger.
 * @tparam bEnabled Whether logging is enabled.
 * @tparam bThread Whether logging operations use thread synchronization.
 * @tparam FUNCTION The type of the function or callable object to invoke.
 * @param logger_ The logger instance.
 * @param functionLog The function or callable object to invoke if logging is enabled for the message severity.
 *
 * @code
 * gd::log::basic_logger<gd::log::severity::debug> loggerBasic;
 * gd::log::log_if_enabled_g<gd::log::severity::debug>(loggerBasic, [](auto&& message_) {
 *    message_.field("action", std::string{"prepare"}) << "debug message";
 * });
 * @endcode
 */
template<severity eMessageSeverity, severity eMinimumSeverity, bool bEnabled, bool bThread, typename FUNCTION>
void log_if_enabled_g(basic_logger<eMinimumSeverity, bEnabled, bThread>& logger_, FUNCTION&& functionLog)
{
   if constexpr( basic_logger<eMinimumSeverity, bEnabled, bThread>::template is_enabled_s<eMessageSeverity>() )
   {
      std::invoke(std::forward<FUNCTION>(functionLog), logger_.template log<eMessageSeverity>());
   }
}

}
