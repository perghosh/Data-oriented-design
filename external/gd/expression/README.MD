## GD::EXPRESSION

| File | Description |
| - | - |
| `gd_expression_code_jinja` | Jinja-like template compiler/renderer built on expression token/runtime |
| `gd_expression_method_01` | Core methods for expression formulas |
| `gd_expression_operator` | Operator overloads for VALUE objects providing intuitive arithmetic operations |
| `gd_expression_parse_state` | State management to track the parsing context for source code, specific to code areas |
| `gd_expression_runtime` | The runtime environment for expression evaluation, container for running expressions |
| `gd_expression_token` | Token item object and logic around tokens, parsing tokens etc |
| `gd_expression_value` | Core value object used in expression, its like a variant with logic built around |
| `gd_expression_value` | The runtime environment used when expressions are evaluated |
| `gd_expression` | Constants, tags and general methods for expression logic  |

### Jinja-like templates

`code_jinja` compiles a template once and renders it many times with values from a `runtime`. Full syntax, filters and differences from Jinja are documented in `gd_expression_code_jinja.h`, more examples are in `target/TOOLS/FileCleaner/playground/PLAY_jinja.cpp`.

```cpp
gd::expression::runtime runtime_;
runtime_.add( { static_cast<unsigned>(gd::expression::uMethodDefaultSize_g), gd::expression::pmethodDefault_g, "" } );
runtime_.add( { static_cast<unsigned>(gd::expression::uMethodStringSize_g), gd::expression::pmethodString_g, "str" } );
runtime_.add( "admin", true );
runtime_.add( "name", std::string("ada") );

gd::expression::code_jinja codeJinja;
auto result_ = codeJinja.compile( "{% if admin and name %}{{ name | upper }}{% else %}guest{% endif %}", runtime_ );

std::string stringOutput;
if( result_.first == true ) { result_ = codeJinja.render( runtime_, &stringOutput ); } // ADA
if( result_.first == false ) { /* result_.second holds the error message */ }
```




