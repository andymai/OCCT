// Copyright (c) 2026 OPEN CASCADE SAS
//
// This file is part of Open CASCADE Technology software library.
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#include <Geom2d_BSplineCurve.hxx>
#include <Geom2d_Circle.hxx>
#include <Geom2d_TrimmedCurve.hxx>
#include <Geom2dConvert.hxx>
#include <gp_Ax2d.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec2d.hxx>
#include <NCollection_Array1.hxx>
#include <NCollection_HArray1.hxx>
#include <Precision.hxx>

#include <gtest/gtest.h>

#include <cmath>

// Test that concatenating a closed chain without the closed flag keeps the chain's order, as
// GeomConvert::ConcatC1 does since OCC26446: the result starts where the first curve starts. The
// last curve meets both ends of the curves before it, and must still be added after them.
TEST(Geom2dConvertTest, ConcatC1KeepsOrderOfClosedChain)
{
  const occ::handle<Geom2d_Circle> aCircle =
    new Geom2d_Circle(gp_Ax2d(gp_Pnt2d(0.0, 0.0), gp_Dir2d(1.0, 0.0)), 1.0);
  const occ::handle<Geom2d_TrimmedCurve> anUpperHalf = new Geom2d_TrimmedCurve(aCircle, 0.0, M_PI);
  const occ::handle<Geom2d_TrimmedCurve> aLowerHalf =
    new Geom2d_TrimmedCurve(aCircle, M_PI, 2.0 * M_PI);

  NCollection_Array1<occ::handle<Geom2d_BSplineCurve>> aCurves(0, 1);
  aCurves(0) = Geom2dConvert::CurveToBSplineCurve(anUpperHalf);
  aCurves(1) = Geom2dConvert::CurveToBSplineCurve(aLowerHalf);
  NCollection_Array1<double> aTolerances(0, 0);
  aTolerances(0) = Precision::Confusion();

  occ::handle<NCollection_HArray1<int>>                              anIndices;
  occ::handle<NCollection_HArray1<occ::handle<Geom2d_BSplineCurve>>> aConcatenated;
  bool                                                               isClosed = false;
  Geom2dConvert::ConcatC1(aCurves,
                          aTolerances,
                          anIndices,
                          aConcatenated,
                          isClosed,
                          Precision::Confusion());

  ASSERT_FALSE(aConcatenated.IsNull());
  ASSERT_EQ(aConcatenated->Length(), 1);
  const occ::handle<Geom2d_BSplineCurve>& aResult = aConcatenated->Value(aConcatenated->Lower());
  EXPECT_TRUE(aResult->StartPoint().IsEqual(gp_Pnt2d(1.0, 0.0), Precision::Confusion()));

  // Through the upper half first: up from (1, 0), not down.
  gp_Pnt2d aPoint;
  gp_Vec2d aTangent;
  aResult->D1(aResult->FirstParameter(), aPoint, aTangent);
  EXPECT_GT(aTangent.Y(), 0.0);
}
