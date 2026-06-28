#include "texc/app/doctor_service.hpp"
#include "fakes/fake_process_runner.hpp"
#include <gtest/gtest.h>

namespace texc::app {

TEST(DoctorService, ReportsToolStatuses) {
    texc::test::FakeProcessRunner runner;
    runner.set_response("pdflatex", {0, "pdfTeX 3.14159265\nmore"});
    runner.set_response("xelatex", {1, ""});
    runner.set_response("lualatex", {0, "LuaTeX 1.17.0"});
    runner.set_response("latexmk", {0, "Latexmk, John Collins"});
    runner.set_response("biber", {0, "biber version: 2.19"});
    runner.set_response("bibtex", {0, "BibTeX 0.99d"});

    DoctorService svc(runner);
    auto res = svc.check();
    EXPECT_TRUE(res.ok);
    ASSERT_EQ(res.tools.size(), 6u);
    EXPECT_TRUE(res.tools[0].found);
    EXPECT_NE(res.tools[0].version.find("pdfTeX"), std::string::npos);
    EXPECT_FALSE(res.tools[1].found);
}

} // namespace texc::app
