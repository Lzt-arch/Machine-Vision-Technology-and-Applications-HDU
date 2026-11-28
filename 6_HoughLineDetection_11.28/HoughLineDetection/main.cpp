#include "PartEdges.hpp"

int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, [](const mv::Run& run) {
        const auto original = run.read(L"1.jpg");
        const auto edges = part_edges::findEdges(original);
        const auto outer = edges.mask(edges.outerLabel);
        const auto candidates = part_edges::hough(outer);
        const auto sides = part_edges::longSides(outer, candidates, part_edges::longAxis(candidates));

        cv::Mat annotated = original.clone();
        part_edges::drawExtended(annotated, sides.top);
        part_edges::drawExtended(annotated, sides.bottom);

        std::cout << "Extended lines: 2\n";
        part_edges::print("Upper edge", sides.top);
        part_edges::print("Lower edge", sides.bottom);
        const auto comparison = mv::strip({edges.canny, annotated}, original.rows);
        run.save("edge.jpg", edges.canny);
        run.save("end.jpg", annotated);
        run.save("comparison.png", comparison);
        run.show("Exercise 3 | Canny edges / two Hough lines", comparison);
    });
}
