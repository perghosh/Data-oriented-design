// @FILE [tag: log, print] [description: Terminal and CSV formatting for the basic logger] [type: header] [name: gd_log_print.h]

#pragma once

#include "gd_log_basic.h"

#include <array>
#include <iosfwd>
#include <string>
#include <vector>

namespace gd::log
{

/// @brief Layout and colors for one terminal line.
class terminal_options
{
public:
   [[nodiscard]] std::size_t get_severity_column() const noexcept { return m_uSeverityColumn; }
   void set_severity_column(std::size_t uSeverityColumn) noexcept { m_uSeverityColumn = uSeverityColumn; }

   [[nodiscard]] std::size_t get_severity_width() const noexcept { return m_uSeverityWidth; }
   void set_severity_width(std::size_t uSeverityWidth) noexcept { m_uSeverityWidth = uSeverityWidth; }

   [[nodiscard]] std::size_t get_message_gap() const noexcept { return m_uMessageGap; }
   void set_message_gap(std::size_t uMessageGap) noexcept { m_uMessageGap = uMessageGap; }

   [[nodiscard]] bool get_color_enabled() const noexcept { return m_bColor; }
   void set_color_enabled(bool bColor) noexcept { m_bColor = bColor; }

   /// @brief Return the ANSI prefix for a severity; throws std::out_of_range for an invalid severity.
   [[nodiscard]] std::string_view get_severity_color(severity eSeverity) const { return m_arraySeverityColors.at(static_cast<std::size_t>(eSeverity)); }
   /// @brief Set the ANSI prefix (empty disables it); throws std::out_of_range for an invalid severity.
   void set_severity_color(severity eSeverity, std::string stringColor) { m_arraySeverityColors.at(static_cast<std::size_t>(eSeverity)) = std::move(stringColor); }

   [[nodiscard]] std::string_view get_argument_separator() const noexcept { return m_stringArgumentSeparator; }
   void set_argument_separator(std::string stringArgumentSeparator) noexcept { m_stringArgumentSeparator = std::move(stringArgumentSeparator); }

private:
   std::size_t m_uSeverityColumn = 0; ///< Zero-based column where the severity starts.
   std::size_t m_uSeverityWidth = severity_name_g(severity::information).size(); ///< Pad or clip to this width; zero hides severity.
   std::size_t m_uMessageGap = 2; ///< Spaces between severity and message when severity is shown.
   bool m_bColor = false; ///< Enable ANSI colors only for a stream that supports them.
   std::array<std::string, static_cast<std::size_t>(severity::fatal) + 1> m_arraySeverityColors{
      "\x1b[90m", "\x1b[36m", "\x1b[32m", "\x1b[33m", "\x1b[31m", "\x1b[35m"
   }; ///< ANSI prefixes in severity order; an empty prefix disables that color.
   std::string m_stringArgumentSeparator = ", "; ///< Text between rendered arguments.
};

/// @brief CSV settings for the severity and message columns, followed by any requested fields.
class csv_options
{
public:
   [[nodiscard]] char get_delimiter() const noexcept { return m_iDelimiter; }
   void set_delimiter(char iDelimiter) noexcept { m_iDelimiter = iDelimiter; }

   [[nodiscard]] const std::vector<std::string>& get_fields() const noexcept { return m_vectorFields; }
   void set_fields(std::vector<std::string> vectorFields) noexcept { m_vectorFields = std::move(vectorFields); }

private:
   char m_iDelimiter = ','; ///< Printable ASCII other than a quote, or a tab.
   std::vector<std::string> m_vectorFields; ///< Additional named columns in order; missing fields are empty.
};

/**
 * @brief Render a line without a trailing newline; escape ASCII controls in the payload.
 * @param argumentsMessage stored log record, with severity metadata first
 * @param optionsTerminal layout configuration
 * @return formatted line; missing or invalid severity is shown as "unknown"
 */
[[nodiscard]] std::string format_terminal_g(const gd::argument::arguments& argumentsMessage, const terminal_options& optionsTerminal = {});

/**
 * @brief Render a CSV row without a record terminator.
 * @param argumentsMessage stored log record, with severity metadata first
 * @param optionsCsv delimiter and extra columns; a repeated field name uses the first match
 * @return CSV row containing the severity label, complete rendered payload, and selected field values
 * @throws std::invalid_argument if the delimiter is invalid
 */
[[nodiscard]] std::string format_csv_g(const gd::argument::arguments& argumentsMessage, const csv_options& optionsCsv = {});

/**
 * @brief Render the optional CSV header without a record terminator.
 * @param optionsCsv options to share with the row formatter
 * @return header with the same columns as the row formatter
 * @throws std::invalid_argument if the delimiter is invalid
 */
[[nodiscard]] std::string csv_header_g(const csv_options& optionsCsv = {});

/**
 * @brief Create a dump callback that writes one terminal line and a newline per record.
 * @code
 * gd::log::terminal_options optionsTerminal;
 * optionsTerminal.set_color_enabled(true); // for an ANSI-capable terminal
 * loggerBasic.set_callback(gd::log::terminal_callback_g(std::cout, optionsTerminal));
 * loggerBasic.log<gd::log::severity::warning>("retry", 3);
 * loggerBasic.dump();
 * @endcode
 * @param ostreamOutput stream that must outlive the callback, including any destructor dump
 * @param optionsTerminal layout configuration copied into the callback
 * @return callback suitable for basic_logger::set_callback or basic_logger::dump
 * @throws std::ios_base::failure from the callback if writing fails
 */
[[nodiscard]] basic_logger<>::callback_type terminal_callback_g(std::ostream& ostreamOutput, terminal_options optionsTerminal = {});

/**
 * @brief Create a dump callback that writes CSV rows terminated by a newline.
 * @details Write csv_header_g explicitly if the destination needs a header.
 * @param ostreamOutput stream that must outlive the callback, including any destructor dump
 * @param optionsCsv delimiter and columns copied into the callback
 * @return callback suitable for basic_logger::set_callback or basic_logger::dump
 * @throws std::invalid_argument from the callback if the delimiter is invalid
 * @throws std::ios_base::failure from the callback if writing fails
 */
[[nodiscard]] basic_logger<>::callback_type csv_callback_g(std::ostream& ostreamOutput, csv_options optionsCsv = {});

}