// @FILE [tag: log, print] [description: Terminal and CSV formatting for the basic logger] [type: source] [name: gd_log_print.cpp]

#include "gd_log_print.h"

#include <ostream>
#include <stdexcept>
#include <tuple>

namespace gd::log
{
namespace
{

using arguments_type = gd::argument::arguments;

/// Split off only the leading logger metadata; a later field named "severity" is ordinary payload.
auto split_record(const arguments_type& argumentsMessage)
{
   auto itPayload = argumentsMessage.cbegin();
   std::string_view stringSeverity;
   unsigned uSeverity = static_cast<unsigned>(severity::fatal) + 1;
   if( itPayload != argumentsMessage.cend() && itPayload.compare_name(basic_logger<>::severity_key_s) && itPayload->is_uint32() )
   {
      uSeverity = itPayload->as_uint();
      if( uSeverity <= static_cast<unsigned>(severity::fatal) ) stringSeverity = severity_name_g(static_cast<severity>(uSeverity));
      ++itPayload;
   }
   if( stringSeverity.empty() ) stringSeverity = "unknown";
   return std::tuple{itPayload, stringSeverity, uSeverity};
}

/// Keep ASCII line breaks and escape sequences in the payload visible instead of executing them.
void append_terminal_text(std::string& stringLine, std::string_view stringText)
{
   constexpr std::string_view stringHex = "0123456789ABCDEF";
   for( const unsigned char uCharacter : stringText )
   {
      switch( uCharacter )
      {
      case '\r': stringLine += "\\r"; break;
      case '\n': stringLine += "\\n"; break;
      case '\t': stringLine += "\\t"; break;
      default:
         if( uCharacter < 0x20 || uCharacter == 0x7f )
         {
            stringLine += "\\x";
            stringLine += stringHex[uCharacter >> 4];
            stringLine += stringHex[uCharacter & 0x0f];
         }
         else stringLine += static_cast<char>(uCharacter);
      }
   }
}

void validate_delimiter(char iDelimiter)
{
   if( iDelimiter != '\t' && (iDelimiter < ' ' || iDelimiter > '~' || iDelimiter == '"') )
      throw std::invalid_argument("CSV delimiter must be printable ASCII other than a quote, or a tab");
}

/// Quote whole cells and double embedded quotes without rewriting embedded newlines.
void append_csv_cell(std::string& stringRow, std::string_view stringValue, char iDelimiter)
{
   if( stringValue.find(iDelimiter) == std::string_view::npos && stringValue.find_first_of("\"\r\n") == std::string_view::npos )
   {
      stringRow += stringValue;
      return;
   }

   stringRow += '"';
   for( char iCharacter : stringValue )
   {
      if( iCharacter == '"' ) stringRow += '"';
      stringRow += iCharacter;
   }
   stringRow += '"';
}

void write_line(std::ostream& ostreamOutput, std::string stringLine)
{
   stringLine += '\n';
   if( !ostreamOutput.write(stringLine.data(), static_cast<std::streamsize>(stringLine.size())) )
      throw std::ios_base::failure("unable to write log record");
}

}

std::string format_terminal_g(const gd::argument::arguments& argumentsMessage, const terminal_options& optionsTerminal)
{
   const auto [itPayload, stringSeverity, uSeverity] = split_record(argumentsMessage);
   std::string stringLine(optionsTerminal.get_severity_column(), ' ');
   const auto uSeverityWidth = optionsTerminal.get_severity_width();
   if( uSeverityWidth != 0 )
   {
      std::string_view stringColor;
      if( optionsTerminal.get_color_enabled() && uSeverity <= static_cast<unsigned>(severity::fatal) )
         stringColor = optionsTerminal.get_severity_color(static_cast<severity>(uSeverity));

      const auto stringLabel = stringSeverity.substr(0, uSeverityWidth);
      stringLine += stringColor;
      stringLine += stringLabel;
      if( stringColor.empty() == false ) stringLine += "\x1b[0m";
      stringLine.append(uSeverityWidth - stringLabel.size(), ' ');
      stringLine.append(optionsTerminal.get_message_gap(), ' ');
   }

   append_terminal_text(stringLine, argumentsMessage.print(itPayload, argumentsMessage.cend(), optionsTerminal.get_argument_separator()));
   return stringLine;
}

std::string format_csv_g(const gd::argument::arguments& argumentsMessage, const csv_options& optionsCsv)
{
   const char iDelimiter = optionsCsv.get_delimiter();
   validate_delimiter(iDelimiter);
   const auto [itPayload, stringSeverity, uSeverity] = split_record(argumentsMessage);
   std::string stringRow;
   append_csv_cell(stringRow, stringSeverity, iDelimiter);
   stringRow += iDelimiter;
   append_csv_cell(stringRow, argumentsMessage.print(itPayload), iDelimiter);
   for( const auto& stringField : optionsCsv.get_fields() )
   {
      stringRow += iDelimiter;
      if( itPayload != argumentsMessage.cend() )
         append_csv_cell(stringRow, argumentsMessage.find_argument(stringField, itPayload).as_string(), iDelimiter);
   }
   return stringRow;
}

std::string csv_header_g(const csv_options& optionsCsv)
{
   const char iDelimiter = optionsCsv.get_delimiter();
   validate_delimiter(iDelimiter);
   std::string stringHeader;
   append_csv_cell(stringHeader, "severity", iDelimiter);
   stringHeader += iDelimiter;
   append_csv_cell(stringHeader, "message", iDelimiter);
   for( const auto& stringField : optionsCsv.get_fields() )
   {
      stringHeader += iDelimiter;
      append_csv_cell(stringHeader, stringField, iDelimiter);
   }
   return stringHeader;
}

basic_logger<>::callback_type terminal_callback_g(std::ostream& ostreamOutput, terminal_options optionsTerminal)
{
   return [&ostreamOutput, optionsTerminal = std::move(optionsTerminal)](const arguments_type& argumentsMessage)
   {
      write_line(ostreamOutput, format_terminal_g(argumentsMessage, optionsTerminal));
   };
}

basic_logger<>::callback_type csv_callback_g(std::ostream& ostreamOutput, csv_options optionsCsv)
{
   return [&ostreamOutput, optionsCsv = std::move(optionsCsv)](const arguments_type& argumentsMessage)
   {
      write_line(ostreamOutput, format_csv_g(argumentsMessage, optionsCsv));
   };
}

}