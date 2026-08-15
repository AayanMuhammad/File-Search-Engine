# MiniSearch

A multithreaded search engine built in C/C++ that indexes files, processes search queries, and serves ranked results through a custom HTTP server.

## Overview

MiniSearch implements the core components of a search engine from the ground up. The system crawls and parses files, builds an inverted index for efficient document lookup, processes user queries against the index, and exposes search functionality through a multithreaded HTTP server.

The project combines data structures, file processing, networking, concurrency, and systems programming into an end-to-end search pipeline.

## Features

- Crawls and parses collections of files for searchable content
- Builds an inverted index mapping terms to matching documents
- Processes multi-word search queries and ranks matching results
- Persists and reloads index data using custom binary file formats
- Implements HTTP request parsing and response generation
- Serves search requests through a custom C++ HTTP server
- Handles multiple client connections using a thread pool
- Uses TCP/IP sockets for client-server communication
- Manages memory and resources using low-level C/C++ abstractions

## Architecture

The search pipeline is organized into several stages:

**File Crawling → Document Parsing → Index Construction → Query Processing → HTTP Server → Search Results**

The earlier components construct and persist the search index, while the server layer loads that index and handles incoming search requests concurrently.

## Technical Highlights

- **Search & Indexing:** Inverted indexes, hash tables, document tables, and query processing
- **Systems Programming:** Manual memory/resource management and low-level file I/O
- **Networking:** TCP/IP socket programming and HTTP request/response handling
- **Concurrency:** Thread-pool architecture for processing multiple client connections
- **Persistence:** Serialization and deserialization of index structures to disk
- **Testing:** Unit tests for indexing, file processing, networking, and server components

## Tech Stack

- C
- C++
- POSIX APIs
- TCP/IP Sockets
- HTTP
- Multithreading
- Make
