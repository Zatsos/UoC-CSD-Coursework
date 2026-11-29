package servlets;

import database.tables.EditPetKeepersTable;
import mainClasses.PetKeeper;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

import java.io.IOException;
import java.sql.SQLException;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Map;
import com.google.gson.Gson;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.io.BufferedReader;
import java.io.InputStreamReader;

public class SortingPetKeepersByDistance extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        String petType = request.getParameter("petType");

        try {
            EditPetKeepersTable petKeepersTable = new EditPetKeepersTable();
            ArrayList<PetKeeper> availableKeepers = petKeepersTable.getAvailableKeepersWithLocation(petType);
            String jsonResponse = new Gson().toJson(availableKeepers);
            response.getWriter().write(jsonResponse);
        } catch (ClassNotFoundException | SQLException e) {
            e.printStackTrace();
            response.setStatus(500);
            response.getWriter().write("An error occurred while retrieving available pet keepers.");
        }
    }

}