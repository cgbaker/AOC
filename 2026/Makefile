# Find all dayNN.cxx files, extract NN, sort numerically, take the largest
LATEST := $(shell ls day*.cxx 2>/dev/null | sed -E 's/day([0-9]+)\.cxx/\1/' | sort -n | tail -1)

# std::linalg via kokkos/stdBLAS (+ kokkos/mdspan), cloned in ../third_party
TP := ../third_party
LINALG_FLAGS := -DMDSPAN_USE_PAREN_OPERATOR=1 -I$(TP)/stdBLAS/include -I$(TP)/stdBLAS/include/experimental -I$(TP)/mdspan/include

# stdBLAS needs a generated config header (normally produced by CMake). Concepts on, everything else off.
LINALG_CONFIG := $(TP)/stdBLAS/include/experimental/__p1673_bits/linalg_config.h
$(LINALG_CONFIG): $(LINALG_CONFIG).in
	@echo Generating $@...
	@sed -E -e 's/^#cmakedefine (LINALG_ENABLE_CONCEPTS)$$/#define \1/' -e '/^#cmakedefine/d' $< > $@

# Default target: run the latest day
default: run$(LATEST)

# Pattern rule: build dayNN from dayNN.cxx
day%: day%.cxx $(LINALG_CONFIG)
	@echo Compiling $@...
	@g++ -g -std=c++26 $(LINALG_FLAGS) $< -o $@

# Pattern rule: run sample + real inputs
run%: day% input%.txt sample%.txt
	@echo "# Sample"
	@./$< sample$*.txt
	@echo "# Real"
	@./$< input$*.txt

# Pattern rule: run sample + real inputs
run05: day05
	@./$<
