#include "PartEdges.hpp"

int wmain(int argc, wchar_t* argv[]) {
    return mv::start(argc, argv, [](const mv::Run& run) {
        const auto original = run.read(L"1.jpg");
        const auto edges = part_edges::findEdges(original);
        const auto outer = edges.mask(edges.outerLabel);
        const auto exteriorCandidates = part_edges::hough(outer);
        const auto axis = part_edges::longAxis(exteriorCandidates);
        const auto exterior = part_edges::longSides(outer, exteriorCandidates, axis);
        const auto right = part_edges::rightEnd(outer, exteriorCandidates, axis);

        const auto slot = edges.slotMask();
        const auto interior = part_edges::longSides(slot, part_edges::hough(slot), axis);

        cv::Mat annotated = original.clone();
        const int thickness = std::min(original.cols, original.rows) < 160 ? 1 : 3;
        part_edges::draw(annotated, exterior.top, thickness);
        part_edges::draw(annotated, exterior.bottom, thickness);
        part_edges::draw(annotated, right, thickness);
        part_edges::draw(annotated, interior.top, thickness);
        part_edges::draw(annotated, interior.bottom, thickness);

        std::cout << "Finite line segments: 5\n";
        part_edges::print("Outer upper edge", exterior.top);
        part_edges::print("Outer lower edge", exterior.bottom);
        part_edges::print("Outer right edge", right);
        part_edges::print("Slot upper edge", interior.top);
        part_edges::print("Slot lower edge", interior.bottom);
        run.save("end.png", annotated);
        run.show("Exercise 4 | five Hough line segments", annotated);
    });
}
