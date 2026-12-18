# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html
import os
import sys
sys.path.insert(0, os.path.abspath('..'))

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

project = 'OSBK Purple-module main-firmware'
copyright = '2024, AG quelloffene Technologieentwicklung, Alfred-Wegener-Institut'
author = 'AG quelloffene Technologieentwicklung, Alfred-Wegener-Institut'

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

extensions = [
    'sphinx_rtd_theme',
    'sphinx.ext.autodoc',
    'breathe',
]

breathe_projects = {project: "../doxygen/xml/"}
breathe_default_project = project
breathe_implementation_filename_extensions = ['.c', '.cc', '.cpp']
breathe_show_include = False

templates_path = ['_templates']
exclude_patterns = []



# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'sphinx_rtd_theme'
html_static_path = ['_static']
html_logo = 'img/white_logo_transparent_background.png'
