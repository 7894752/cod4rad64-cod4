#line 1 "C:\\trees\\cod3\\cod3src\\src\\universal\\linearmapping.cpp"
/*
===========================================================================
cod4rad (Call of Duty 4 tools, 2007) - linear (planar texture) mapping solver (universal/linearmapping).
===========================================================================
*/
#include <math.h>
#include <string.h>
#include "com_math.h"
#include "assertive.h"
#include "linearmapping.h"

/*
=============
LUDecomposition
=============
*/
static bool LUDecomposition( double a[3][3], int permutation[3] )
{
	double scale[3];
	int i;
	int j;
	int k;
	int pivot;
	double largest;
	double value;
	double sum;

	for ( i = 0; i < 3; i++ )
	{
		largest = 0.0;
		for ( j = 0; j < 3; j++ )
		{
			value = fabs( a[i][j] );
			if ( largest < value )
				largest = value;
		}
		if ( largest == 0.0 )
			return false;
		scale[i] = 1.0 / largest;
	}
	pivot = 0;
	for ( j = 0; ; j++ )
	{
		for ( i = 0; i < j; i++ )
		{
			sum = a[i][j];
			for ( k = 0; k < i; k++ )
				sum -= a[i][k] * a[k][j];
			a[i][j] = sum;
		}
		largest = 0.0;
		for ( i = j; i < 3; i++ )
		{
			sum = a[i][j];
			for ( k = 0; k < j; k++ )
				sum -= a[i][k] * a[k][j];
			a[i][j] = sum;
			value = fabs( sum ) * scale[i];
			if ( largest < value )
			{
				largest = value;
				pivot = i;
			}
		}
		if ( a[pivot][j] == 0.0 )
			return false;
		if ( j != pivot )
		{
			for ( k = 0; k < 3; k++ )
			{
				value = a[pivot][k];
				a[pivot][k] = a[j][k];
				a[j][k] = value;
			}
			scale[pivot] = scale[j];
		}
		permutation[j] = pivot;
		if ( j == 2 )
			break;
		value = 1.0 / a[j][j];
		for ( i = j + 1; i < 3; i++ )
			a[i][j] *= value;
	}
	return a[0][0] != 0.0 && a[1][1] != 0.0 && a[2][2] != 0.0;
}

/*
=============
LUBackSubstitution
=============
*/
static void LUBackSubstitution( const LinearMappingMatrix matrix, const int permutation[3], double vector[3] )
{
	int firstNonzero;
	int row;
	int column;
	int pivotRow;
	double *pivotValue;
	double sum;

	firstNonzero = -1;
	for ( row = 0; row < 3; row++ )
	{
		pivotRow = permutation[row];
		pivotValue = &vector[pivotRow];
		sum = *pivotValue;
		*pivotValue = vector[row];
		if ( firstNonzero >= 0 )
		{
			for ( column = firstNonzero; column <= row - 1; column++ )
				sum -= matrix[row][column] * vector[column];
		}
		else if ( sum != 0.0 )
		{
			firstNonzero = row;
		}
		vector[row] = sum;
	}
	for ( row = 2; row >= 0; row-- )
	{
		double sum = vector[row];
		for ( column = row + 1; column < 3; column++ )
			sum -= matrix[row][column] * vector[column];
		vector[row] = sum / matrix[row][row];
	}
}

/*
=============
ImproveAnswer
=============
*/
static void ImproveAnswer( const LinearMappingMatrix originalMatrix, const LinearMappingMatrix matrix, const int permutation[3],
						   const LinearMappingVector originalVector, double solution[3] )
{
	LinearMappingVector residual;
	int row;
	int column;

	for ( row = 0; row < 3; row++ )
	{
		residual[row] = -originalVector[row];
		for ( column = 0; column < 3; column++ )
			residual[row] += originalMatrix[row][column] * solution[column];
	}
	LUBackSubstitution( matrix, permutation, residual );
	solution[0] -= residual[0];
	solution[1] -= residual[1];
	solution[2] -= residual[2];
}

#line 136
/*
=============
SolveEquations
=============
*/
static void SolveEquations( const LinearMappingMatrix originalMatrix, const LinearMappingMatrix matrix, const int permutation[3],
							float x, float y, float z, float vec[4], int xIndex, int yIndex, int zIndex )
{
	LinearMappingVector vector;
	LinearMappingVector originalVector;

	vector[0] = x;
	vector[1] = y;
	vector[2] = z;
	originalVector[0] = x;
	originalVector[1] = y;
	originalVector[2] = z;
	LUBackSubstitution( matrix, permutation, vector );
	ImproveAnswer( originalMatrix, matrix, permutation, originalVector, vector );
	vec[xIndex] = (float)vector[0];
	vec[yIndex] = (float)vector[1];
	vec[zIndex] = 0.0f;
	vec[3] = (float)vector[2];
	assertVec4NotNaN( vec );
}

/*
=============
SetupLinearMapping
=============
*/
bool SetupLinearMapping( const float normal[3], const float first[3], const float second[3], const float third[3],
						 LinearMappingSolver *solver )
{
	solver->zIndex = Vec3MajorAxis( normal );
	solver->xIndex = ~solver->zIndex & 1;
	solver->yIndex = ~solver->zIndex & 2;
	solver->matrix[0][0] = first[solver->xIndex];
	solver->matrix[0][1] = first[solver->yIndex];
	solver->matrix[0][2] = 1.0;
	solver->matrix[1][0] = second[solver->xIndex];
	solver->matrix[1][1] = second[solver->yIndex];
	solver->matrix[1][2] = 1.0;
	solver->matrix[2][0] = third[solver->xIndex];
	solver->matrix[2][1] = third[solver->yIndex];
	solver->matrix[2][2] = 1.0;
	memcpy( solver->factor, solver->matrix, sizeof( solver->matrix ) );
	if ( !LUDecomposition( solver->factor, solver->permutation ) )
		return false;
	return true;
}

#line 182
/*
=============
SolveLinearMapping
=============
*/
void SolveLinearMapping( const LinearMappingSolver *solver, float x, float y, float z, float solution[4] )
{
	assert( solver );
	SolveEquations( solver->matrix, solver->factor, solver->permutation, x, y, z, solution, solver->xIndex, solver->yIndex, solver->zIndex );
}
