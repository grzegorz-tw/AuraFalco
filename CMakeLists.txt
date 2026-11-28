cmake_minimum_required(VERSION 3.20)

project(AURA
	VERSION 0.0.1
	DESCRIPTION "Aura Drone RC system"
	LANGUAGES C CXX
)

add_subdirectory(aura_fc)
add_subdirectory(aura_gc)