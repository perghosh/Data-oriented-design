#include <string>
#include <vector>

#include "gd/expression/gd_expression_code_jinja.h"
#include "gd/expression/gd_expression_method_01.h"

#include "catch2/catch_amalgamated.hpp"

namespace
{
   std::pair<bool, std::string> compile_and_render_s(const std::string_view& stringTemplate, gd::expression::runtime& runtime_, std::string& stringResult)
   {
      gd::expression::code_jinja codeJinja;
      auto resultCompile = codeJinja.compile(stringTemplate, runtime_);
      if(resultCompile.first == false) { return resultCompile; }
      return codeJinja.render(runtime_, &stringResult);
   }

   gd::expression::runtime make_runtime_s()
   {
      gd::expression::runtime runtime_;
      runtime_.add({ static_cast<unsigned>(gd::expression::uMethodDefaultSize_g), gd::expression::pmethodDefault_g, "" });
      runtime_.add({ static_cast<unsigned>(gd::expression::uMethodStringSize_g), gd::expression::pmethodString_g, "str" });
      return runtime_;
   }

   /// rendered text, or "ERROR: message" so a failed assert shows the reason
   std::string render_s(const std::string_view& stringTemplate, gd::expression::runtime& runtime_)
   {
      std::string stringResult;
      auto result_ = compile_and_render_s(stringTemplate, runtime_, stringResult);
      return result_.first == true ? stringResult : "ERROR: " + result_.second;
   }
}

TEST_CASE("[jinja] render plain text and expression", "[jinja]")
{
   gd::expression::runtime runtime_;
   runtime_.add("name", std::string("Ada"));
   runtime_.add("count", int64_t(5));

   std::string stringRendered;
   auto result_ = compile_and_render_s("Hello {{ name }}! Count={{ count }}", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "Hello Ada! Count=5");
}

TEST_CASE("[jinja] if elif else branches", "[jinja]")
{
   const std::string_view stringTemplate = "{% if value > 10 %}big{% elif value == 10 %}equal{% else %}small{% endif %}";

   SECTION("if-branch")
   {
      gd::expression::runtime runtime_;
      runtime_.add("value", int64_t(12));
      std::string stringRendered;
      auto result_ = compile_and_render_s(stringTemplate, runtime_, stringRendered);
      REQUIRE(result_.first == true);
      REQUIRE(stringRendered == "big");
   }

   SECTION("elif-branch")
   {
      gd::expression::runtime runtime_;
      runtime_.add("value", int64_t(10));
      std::string stringRendered;
      auto result_ = compile_and_render_s(stringTemplate, runtime_, stringRendered);
      REQUIRE(result_.first == true);
      REQUIRE(stringRendered == "equal");
   }

   SECTION("else-branch")
   {
      gd::expression::runtime runtime_;
      runtime_.add("value", int64_t(2));
      std::string stringRendered;
      auto result_ = compile_and_render_s(stringTemplate, runtime_, stringRendered);
      REQUIRE(result_.first == true);
      REQUIRE(stringRendered == "small");
   }
}

TEST_CASE("[jinja] translate python keywords", "[jinja]")
{
   gd::expression::runtime runtime_;
   runtime_.add("enabled", true);
   runtime_.add("deleted", false);
   runtime_.add("value", nullptr);

   std::string stringRendered;
   auto result_ = compile_and_render_s("{% if enabled and not deleted and value == none %}ok{% else %}fail{% endif %}", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "ok");
}

TEST_CASE("[jinja] while and set statements", "[jinja]")
{
   gd::expression::runtime runtime_;

   std::string stringRendered;
   auto result_ = compile_and_render_s("{% set i = 0 %}{% while i < 4 %}{{ i }}{% set i = i + 1 %}{% endwhile %}", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "0123");
}

TEST_CASE("[jinja] for loop expression", "[jinja]")
{
   gd::expression::runtime runtime_;

   std::string stringRendered;
   auto result_ = compile_and_render_s("{% for i = 1, i <= 3, i = i + 1 %}{{ i }}{% endfor %}", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "123");
}

TEST_CASE("[jinja] comments and escaped text", "[jinja]")
{
   gd::expression::runtime runtime_;

   std::string stringRendered;
   auto result_ = compile_and_render_s("line1\n{# ignore me #}\"line2\"", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "line1\n\"line2\"");
}

TEST_CASE("[jinja] compile errors report invalid tags", "[jinja]")
{
   gd::expression::runtime runtime_;
   gd::expression::code_jinja codeJinja;

   auto resultMissingClose = codeJinja.compile("{{ name", runtime_);
   REQUIRE(resultMissingClose.first == false);

   auto resultUnsupported = codeJinja.compile("{% include \"x\" %}", runtime_);
   REQUIRE(resultUnsupported.first == false);
}

TEST_CASE("[jinja] render validates output pointer", "[jinja]")
{
   gd::expression::runtime runtime_;
   gd::expression::code_jinja codeJinja;

   auto resultCompile = codeJinja.compile("ok", runtime_);
   REQUIRE(resultCompile.first == true);

   auto resultRender = codeJinja.render(runtime_, nullptr);
   REQUIRE(resultRender.first == false);
}

TEST_CASE("[jinja] for loop with break and continue", "[jinja]")
{
   gd::expression::runtime runtime_;

   std::string stringRendered;
   auto result_ = compile_and_render_s(
      "{% for i = 1, i <= 6, i = i + 1 %}"
      "{% if i == 2 %}{% continue %}{% endif %}"
      "{% if i == 5 %}{% break %}{% endif %}"
      "{{ i }}"
      "{% endfor %}", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "134");
}

TEST_CASE("[jinja] nested if in while loop", "[jinja]")
{
   gd::expression::runtime runtime_;

   std::string stringRendered;
   auto result_ = compile_and_render_s(
      "{% set i = 0 %}"
      "{% while i < 5 %}"
      "{% if i % 2 == 0 %}E{% else %}O{% endif %}"
      "{% set i = i + 1 %}"
      "{% endwhile %}", runtime_, stringRendered);

   REQUIRE(result_.first == true);
   REQUIRE(stringRendered == "EOEOE");
}

TEST_CASE("[jinja] render adds no hidden variables", "[jinja]")
{
   gd::expression::runtime runtime_;

   REQUIRE(render_s("hello", runtime_) == "hello");
   REQUIRE(runtime_.m_vectorVariable.empty() == true);
}

TEST_CASE("[jinja] core operator precedence with source views", "[jinja]")
{
   gd::expression::runtime runtime_;
   runtime_.add("a", int64_t(1));
   runtime_.add("b", int64_t(5));

   std::vector<gd::expression::token> vectorInfix;
   std::vector<gd::expression::token> vectorPostfix;
   REQUIRE(gd::expression::token::parse_s("a == 1 && b == 5", vectorInfix, gd::expression::tag_formula{}).first == true);
   REQUIRE(gd::expression::token::compile_s(vectorInfix, vectorPostfix, gd::expression::tag_postfix{}).first == true);

   gd::expression::value valueResult;
   REQUIRE(gd::expression::token::calculate_s(vectorPostfix, &valueResult, runtime_).first == true);
   REQUIRE(valueResult.as_bool() == true);
}

TEST_CASE("[jinja] core method call runs once", "[jinja]")
{
   gd::expression::runtime runtime_;
   runtime_.add({ static_cast<unsigned>(gd::expression::uMethodDefaultSize_g), gd::expression::pmethodDefault_g, "" });
   runtime_.add({ static_cast<unsigned>(gd::expression::uMethodStringSize_g), gd::expression::pmethodString_g, "str" });
   runtime_.add("name", std::string("ada"));

   std::vector<gd::expression::token> vectorInfix;
   std::vector<gd::expression::token> vectorPostfix;
   REQUIRE(gd::expression::token::parse_s("str::toupper(name)", vectorInfix, gd::expression::tag_formula{}).first == true);
   REQUIRE(gd::expression::token::compile_s(vectorInfix, vectorPostfix, gd::expression::tag_postfix{}).first == true);

   gd::expression::value valueResult;
   auto result_ = gd::expression::token::calculate_s(vectorPostfix, &valueResult, runtime_);
   REQUIRE(result_.first == true);
   REQUIRE(valueResult.as_string() == "ADA");
}

TEST_CASE("[jinja] compile errors for unterminated comment", "[jinja]")
{
   gd::expression::runtime runtime_;
   gd::expression::code_jinja codeJinja;

   auto result_ = codeJinja.compile("start {# open comment", runtime_);
   REQUIRE(result_.first == false);
}

TEST_CASE("[jinja] template text is copied verbatim", "[jinja]")
{
   auto runtime_ = make_runtime_s();

   REQUIRE(render_s("{ a } \"q\" 'x' \\n\n\t{{ 1 }} }} %} {", runtime_) == "{ a } \"q\" 'x' \\n\n\t1 }} %} {");
   REQUIRE(render_s("{{ '}}' }}{% if 'a %}' == 'a %}' %}ok{% endif %}", runtime_) == "}}ok");
   REQUIRE(render_s("{% raw %}{{ x }} {% if %}{% endraw %}!", runtime_) == "{{ x }} {% if %}!");
   REQUIRE(render_s("", runtime_) == "");
}

TEST_CASE("[jinja] python logic, truthiness and comparisons", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   runtime_.add("name", std::string(""));
   runtime_.add("zero", int64_t(0));
   runtime_.add("flag", false);
   runtime_.add("nothing", nullptr);

   REQUIRE(render_s("{{ name or 'guest' }}|{{ 'a' and 'b' }}|{{ zero and missing }}", runtime_) == "guest|b|0");
   REQUIRE(render_s("{{ not zero == 1 }} {{ not(name) }} {{ !flag }}", runtime_) == "true true true");
   REQUIRE(render_s("{{ flag == false }} {{ nothing == none }} {{ nothing != 0 }} {{ '1' == 1 }}", runtime_) == "true true true false");
   REQUIRE(render_s("{{ 2 < 2.5 }} {{ 1 == 1.0 }} {{ 'a' < 'b' }} {{ 3 >= 4 }}", runtime_) == "true true true false");
   REQUIRE(render_s("{{ (1 < 2) and (zero == 0 or missing) }}", runtime_) == "true");
   REQUIRE(render_s("{{ 7 mod 4 }} {{ 6 xor 3 }} {{ 6 & 3 }}", runtime_) == "3 5 2");
}

TEST_CASE("[jinja] output formatting and concatenation", "[jinja]")
{
   auto runtime_ = make_runtime_s();

   REQUIRE(render_s("[{{ none }}] {{ True }} {{ 2.5 + 1 }} {{ 1.0 }} {{ 1 + 2.5 }}", runtime_) == "[] true 3.5 1.0 3");
   REQUIRE(render_s("{{ 'n=' ~ 1 + 2 ~ '!' }} {{ 'x' ~ none ~ false == 'xfalse' }}", runtime_) == "n=3! true");
}

TEST_CASE("[jinja] filters", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   runtime_.add("name", std::string("  Ada  "));
   runtime_.add("nothing", nullptr);

   REQUIRE(render_s("{{ name | trim | upper }}", runtime_) == "ADA");
   REQUIRE(render_s("{{ name|trim|length + 1 }}", runtime_) == "4");
   REQUIRE(render_s("{{ 'a-b' | replace('-', '+') }} {{ 'abc' | left(2) }} {{ 'abc' | reverse() }}", runtime_) == "a+b ab cba");
   REQUIRE(render_s("{{ ('a' + 'b') | upper }} {{ 'ab' | str::repeat(2) }}", runtime_) == "AB abab");
   REQUIRE(render_s("{{ nothing | default('x') }} {{ 'y' | default('x') }}", runtime_) == "x y");
   REQUIRE(render_s("{{ -3 | abs }} {{ 'b' | upper == 'B' }}", runtime_) == "3 true");
}

TEST_CASE("[jinja] functions and unary minus", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   runtime_.add("name", std::string("ada"));
   runtime_.add("x", 1.5);

   auto stringResult = render_s("{{ str::toupper(name) }} {{ max (2, 7) }} {{ abs(-4) + 1 }}", runtime_);
   REQUIRE(stringResult == "ADA 7.0 5");  // core max returns a double
   REQUIRE(render_s("{{ -x }} {{ - -x }} {{ 1 - -x }} {{ 3 * -(1 + 1) }} {{ -abs(-2) }}", runtime_) == "-1.5 1.5 2 -6 -2");
}

TEST_CASE("[jinja] range loops", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   runtime_.add("count", int64_t(3));

   REQUIRE(render_s("{% for i in range(count) %}{{ i }}{% endfor %}", runtime_) == "012");
   REQUIRE(render_s("{% for i in range(1, count + 1) %}{{ i }}{% endfor %}", runtime_) == "123");
   REQUIRE(render_s("{% for i in range(10, 0, -3) %}{{ i }},{% endfor %}", runtime_) == "10,7,4,1,");
   REQUIRE(render_s("[{% for i in range(5, 1) %}{{ i }}{% endfor %}]", runtime_) == "[]");
   REQUIRE(render_s("{% for i in range(9) %}{% if i == 1 %}{% continue %}{% endif %}{% if i == 4 %}{% break %}{% endif %}{{ i }}{% endfor %}", runtime_) == "023");

   // break leaves only the inner loop, its range state must not disturb the outer one
   REQUIRE(render_s("{% for a in range(3) %}{% for b in range(9) %}{% if b > a %}{% break %}{% endif %}{{ b }}{% endfor %};{% endfor %}", runtime_) == "0;01;012;");
}

TEST_CASE("[jinja] code style for, while, set and do", "[jinja]")
{
   auto runtime_ = make_runtime_s();

   REQUIRE(render_s("{% for i = 1, i <= 5, 2 %}{{ i }}{% endfor %}", runtime_) == "135");
   REQUIRE(render_s("{% for i = 3, i > 0, i -= 1 %}{% if i == 2 %}{% continue %}{% endif %}{{ i }}{% endfor %}", runtime_) == "31");
   REQUIRE(render_s("{% set i = 0 %}{% while true %}{% set i += 1 %}{% if i < 3 %}{% continue %}{% endif %}{% break %}{% endwhile %}{{ i }}", runtime_) == "3");
   REQUIRE(render_s("{% set v = 10 %}{% set v -= 1 %}{% set v *= 2 %}{% set v /= 3 %}{% set v %= 4 %}{{ v }}", runtime_) == "2");
   REQUIRE(render_s("[{% do max(1, 2) %}]", runtime_) == "[]");
}

TEST_CASE("[jinja] whitespace control", "[jinja]")
{
   auto runtime_ = make_runtime_s();

   REQUIRE(render_s("a \n {{- 1 -}} \n b", runtime_) == "a1b");
   REQUIRE(render_s("x\n{%- for i in range(2) %}\n- {{ i }}\n{%- endfor %}\ny", runtime_) == "x\n- 0\n- 1\ny");
   REQUIRE(render_s("a {#- c -#} b", runtime_) == "ab");
   REQUIRE(render_s("a {%- raw -%} {{ r }} {%- endraw -%} b", runtime_) == "a{{ r }}b");
}

TEST_CASE("[jinja] compiled template can be copied, moved and rendered again", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   runtime_.add("n", int64_t(1));

   gd::expression::code_jinja codeJinja;
   {
      std::string stringTemplate = "n={{ n }}{% if n > 1 %} many{% endif %}";
      REQUIRE(codeJinja.compile(stringTemplate, runtime_).first == true);
   }                                                                          // source string is gone, the template owns a copy

   gd::expression::code_jinja codeCopy = codeJinja;
   gd::expression::code_jinja codeMoved = std::move(codeJinja);

   std::string stringFirst;
   std::string stringSecond;
   REQUIRE(codeCopy.render(runtime_, &stringFirst).first == true);
   runtime_.set_variable("n", int64_t(2));
   REQUIRE(codeMoved.render(runtime_, &stringSecond).first == true);
   REQUIRE(stringFirst == "n=1");
   REQUIRE(stringSecond == "n=2 many");
}

TEST_CASE("[jinja] invalid templates fail to compile", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   gd::expression::code_jinja codeJinja;

   const char* ppiszTemplate[] = {
      "{{ }}", "{{ 1 + }}", "{{ 1 2 }}", "{{ (1 }}", "{{ 1) }}", "{{ a.b }}", "{{ x | nofilter }}", "{{ | upper }}",
      "{{ abs(1, 2) }}", "{{ 'a' | replace('a') }}", "{{ x | default(1, true) }}", "{{ max(not a, 1) }}", "{{ [1] }}",
      "{% if a = 1 %}{% endif %}", "{% if a %}", "{% endif %}", "{% if a %}{% endfor %}", "{% if a %}{% else %}{% else %}{% endif %}",
      "{% else x %}", "{% break %}", "{% for x in items %}{% endfor %}", "{% for i = 1 %}{% endfor %}", "{% set x %}",
      "{% raw %}", "{% unknown %}", "{% %}"
   };

   for( const char* piszTemplate : ppiszTemplate )
   {
      INFO(piszTemplate);
      auto result_ = codeJinja.compile(piszTemplate, runtime_);
      CHECK(result_.first == false);
      CHECK(codeJinja.empty() == true);
   }

   auto result_ = codeJinja.compile("one\ntwo\n{{ }}", runtime_);
   REQUIRE(result_.second.find("line 3") != std::string::npos);
}

TEST_CASE("[jinja] render errors leave the output unchanged", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   gd::expression::code_jinja codeJinja;

   const char* ppiszTemplate[] = {
      "a{{ missing }}", "a{{ 1 / 0 }}", "a{{ 1 < 'x' }}", "a{{ nomethod(1) }}", "a{% set q += 1 %}",
      "a{% for i in range(1, 5, 0) %}{% endfor %}", "a{% for i in range('x') %}{% endfor %}"
   };

   for( const char* piszTemplate : ppiszTemplate )
   {
      INFO(piszTemplate);
      REQUIRE(codeJinja.compile(piszTemplate, runtime_).first == true);
      std::string stringRendered = "keep";
      CHECK(codeJinja.render(runtime_, &stringRendered).first == false);
      CHECK(stringRendered == "keep");
   }
}

TEST_CASE("[jinja] sample from header documentation", "[jinja]")
{
   auto runtime_ = make_runtime_s();
   runtime_.add("name", std::string("ada"));
   runtime_.add("count", int64_t(3));

   REQUIRE(render_s(R"(Hello {{ name | upper }}!
{%- for i in range(1, count + 1) %}
- item {{ i }}
{%- endfor %})", runtime_) == "Hello ADA!\n- item 1\n- item 2\n- item 3");

   // sample in README.MD
   runtime_.add("admin", true);
   REQUIRE(render_s("{% if admin and name %}{{ name | upper }}{% else %}guest{% endif %}", runtime_) == "ADA");
}

TEST_CASE("[jinja] core coalesce returns first non-null", "[jinja]")
{
   auto runtime_ = make_runtime_s();

   REQUIRE(render_s("{{ coalesce(none, 'first', 'second') }}", runtime_) == "first");
}

TEST_CASE("[jinja] core string reader handles other quote counts", "[jinja]")
{
   auto runtime_ = make_runtime_s();

   REQUIRE(render_s("{{ 'it''s' }}", runtime_) == "it''s");                  // looped forever before
}
