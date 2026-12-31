#include <popl.hpp>

int main(int argc, char** argv)
{
    popl::OptionParser op("Use popl");
    auto number = op.add<popl::Value<int>>("n", "number", "a number");
    op.parse(argc, argv);
    return (number->value_or(0) == 5) ? 0 : 1;
}
