#include "support/TestSupport.h"

using namespace pathcore;

TEST(Grid, RejectsInvalidDimensions) {
    EXPECT_EQ(Grid::create(0, 5).error, ErrorCode::InvalidDimensions);
    EXPECT_EQ(Grid::create(5, -1).error, ErrorCode::InvalidDimensions);
    EXPECT_EQ(Grid::create(Grid::kMaxDimension + 1, 1).error, ErrorCode::InvalidDimensions);
    EXPECT_FALSE(Grid::create(0, 0).grid.has_value());
}

TEST(Grid, RejectsCellCountMismatch) {
    EXPECT_EQ(Grid::fromCells(2, 2, {1, 1, 1}).error, ErrorCode::CellCountMismatch);
}

TEST(Grid, IndexingRoundTrips) {
    const Grid grid = *Grid::create(7, 11).grid;
    for (int r = 0; r < 7; ++r)
        for (int c = 0; c < 11; ++c) EXPECT_EQ(grid.coord(grid.id({r, c})), (Coord{r, c}));
}

TEST(Grid, TracksUniformWeights) {
    Grid grid = *Grid::create(3, 3).grid;
    EXPECT_TRUE(grid.hasUniformWeights());
    grid.setWeight(4, kWall);
    EXPECT_TRUE(grid.hasUniformWeights()) << "walls do not break uniformity";
    grid.setWeight(0, 5);
    EXPECT_FALSE(grid.hasUniformWeights());
    grid.setWeight(0, 1);
    EXPECT_TRUE(grid.hasUniformWeights());
    grid.fill(7);
    EXPECT_TRUE(grid.hasUniformWeights());
}

TEST(Grid, BoundsAndPassability) {
    const auto f = fixtures::parseGrid({"S#", ".G"});
    EXPECT_TRUE(f.grid.isPassable(0, 0));
    EXPECT_FALSE(f.grid.isPassable(0, 1));
    EXPECT_FALSE(f.grid.isPassable(-1, 0));
    EXPECT_FALSE(f.grid.isPassable(0, 2));
}
