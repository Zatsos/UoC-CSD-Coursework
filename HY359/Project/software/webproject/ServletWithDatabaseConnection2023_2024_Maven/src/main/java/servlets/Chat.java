package servlets;


import com.google.gson.Gson;
import database.tables.EditMessagesTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import mainClasses.Message;

import java.io.BufferedReader;
import java.io.IOException;
import java.sql.SQLException;
import java.util.ArrayList;

public class Chat extends HttpServlet {

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        StringBuilder stringBuilder = new StringBuilder();
        String line;
        try (BufferedReader reader = request.getReader()) {
            while ((line = reader.readLine()) != null) {
                stringBuilder.append(line);
            }
        }

        String messageJson = stringBuilder.toString();
        EditMessagesTable messagesTable = new EditMessagesTable();

        try {
            messagesTable.addMessageFromJSON(messageJson);
            response.setStatus(200);
        } catch (Exception e) {
            response.setStatus(500);
            response.getWriter().write("Error saving message: " + e.getMessage());
            e.printStackTrace();
        }
    }

    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        String bookingId = request.getParameter("bookingId");
        if(bookingId == null || bookingId.isEmpty()) {
            response.setStatus(403);
            return;
        }

        ArrayList<Message> messages = null;
        try {
            messages = new EditMessagesTable().databaseToMessage(Integer.parseInt(bookingId));
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }
        String jsonResponse = new Gson().toJson(messages);

        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
//        System.out.println(bookingId+" "+messages);
        response.getWriter().write(jsonResponse);
    }

}